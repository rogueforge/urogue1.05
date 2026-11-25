/*
 * Last Modified: Aug 13, 1993
 */

/*
 * save and restore routines
 *
 */

#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "rogue.h"

static int  putword(long word, int file);
static long getword(int fd);
static FILE *save_open(void);

extern int  rg_play(char *file, int inf, time_t mtime);

struct wb               /* a word, as putword() writes it */
{
    int w1, w2, w3, w4;
};

/*
    save_it()
        Ask where to save the game, and write it there.  save_game() in
        rg.c is the save command, and calls this.
*/

int
save_it(void)
{
    FILE *savefd;
    int ok;
    char    buf[2 * LINELEN];
    char    oldfile[2*LINELEN];

    /* get file name */

    strcpy(oldfile,file_name);

    do
    {
        mpos = 0;

        if (oldfile[0] != '\0')
            msg("Save file [%s]: ", file_name);
        else
            msg("Save file as: ");

        mpos = 0;
        buf[0] = '\0';

        if (get_string(buf, cw) == QUIT)
        {
            msg("");
            return(FALSE);
        }

        if ( (buf[0] == 0) && (oldfile[0] != 0) )
            strcpy(file_name, oldfile);
        else if (buf[0] != 0)
            strcpy(file_name, buf);
        else
        {
            msg("");
            return(FALSE);
        }

        wclear(hw);
        wmove(hw, LINES - 1, 0);
        wrefresh(hw);

        if ((savefd = save_open()) == NULL)
            msg(strerror(errno));    /* fake perror() */
    }
    while (savefd == NULL);

    /* write out encrypted file; one that could not be written is removed */

    ok = save_file(fileno(savefd));

    if (fclose(savefd) != 0 || !ok)
    {
        unlink(file_name);
        msg("Could not save the game: %s", strerror(errno));
        return(FALSE);
    }

    return(TRUE);
}

/*
    save_open()
        Make the file the game is saved in, new and closed to everyone
        else.  A regular file in the way is removed first; anything else
        under that name, a link that could not be removed or something
        that is not a regular file, is neither written to nor written
        through.
*/

static FILE *
save_open(void)
{
    struct stat sb;
    int fd;
    FILE *fp;

    if (stat(file_name, &sb) >= 0 && S_ISREG(sb.st_mode))
        unlink(file_name);

    if ((fd = open(file_name, O_WRONLY | O_CREAT | O_EXCL, 0400)) < 0)
        return(NULL);

    if ((fp = fdopen(fd, "w")) == NULL)
        close(fd);

    return(fp);
}

/*
    save_file()
        Write out the game, encrypted, as rg_save() in rg.c puts it
        together: how it started and the keys it was played with.
        The caller closes the file.
*/

int
save_file(int fd)
{
    wmove(cw, LINES - 1, 0);
    wrefresh(cw);

    return(rg_save(fd));
}

/*
    auto_save()
        Input has ended, and there is nobody to play the game: end it.
        Nothing is saved; a game is saved only when S saves it.
*/

void
auto_save(void)
{
    if (rg_playing())   /* a file being played back is cut short */
        rg_refuse("Sorry, saved game was not played back.");

    endwin();
    exit(1);
}

/*
    restore()
        Read a saved game, and set it going: rg_load() in rg.c reads the
        file and rg_play() gives the game what it started with.  Then
        return, for main() to make the same dungeon, which readchar()
        plays the saved keys back to.  main() calls this before curses
        is started.
*/

int
restore(char *file)
{
    int     infd;
    char    buf[2 * LINELEN];
    struct stat sbuf, lbuf;

    if (strcmp(file, "-r") == 0)
        file = file_name;

    if ((infd = open(file, O_RDONLY | O_NONBLOCK)) < 0 ||
        fstat(infd, &sbuf) < 0)
    {
        perror(file);
        return(FALSE);
    }

    fflush(stdout);
    buf[0] = '\0';

    if (encread(buf, (long) strlen(version) + 1, infd) !=
        (int) strlen(version) + 1 || strcmp(buf, version) != 0)
    {
        buf[strlen(version)] = '\0';
        printf("Save Game Version: %s\nReal Game Version: %s\n", buf, version);
        printf("Sorry, saved game is out of date.\n");
        return(FALSE);
    }

    fflush(stdout);
    lseek(infd, 0L, SEEK_SET);

    /*
     * encwrite() puts two words before what it is given, the seed and
     * the length, and one after.  encread() checks its sum only when
     * the length is that of the rest of the file, so a length that has
     * been changed would go unseen: check it here.
     */

    getword(infd);

    if (getword(infd) != (long) sbuf.st_size - 3 * (long) sizeof(struct wb))
    {
        printf("Sorry, saved game is damaged.\n");
        return(FALSE);
    }

    lseek(infd, 0L, SEEK_SET);

    if (!rg_load(infd, (long) sbuf.st_size - 3 * (long) sizeof(struct wb)))
        return(FALSE);

    /*
     * we do not close the file so that we will have a hold of the inode
     * for as long as possible.  The file is removed once the game has
     * been played back and found to be the one saved, so it must have
     * no other name.
     */

    if (!wizard && !rg_checking() && (sbuf.st_nlink != 1 ||
        (lstat(file, &lbuf) >= 0 && S_ISLNK(lbuf.st_mode))))
    {
        printf("Cannot restore from a linked file\n");
        return(FALSE);
    }

    if (file != file_name && strlen(file) < 2 * LINELEN)
        strcpy(file_name, file);

    return(rg_play(file, infd, sbuf.st_mtime));
}

/*****************************************************************
 *
 *           encwrite, encread: encoded read/write routines
 *
 * The encwrite/encread routines implement a synchronous stream Vernam
 * cipher using a linear congruential random number generator to
 * simulate a one-time pad.  The random seed is encoded and stored in
 * the file using data diffusion (putword,getword).
 *
 * Usage:
 *      encwrite (start, size, outfd);
 *      char *start; long size; int outfd;
 *
 *      encread (start, size, infd);
 *      char *start; long size; int infd;
 *
 * HISTORY
 *
 * 07-May-86  Michael Laman (laman) at NCR Rancho Bernardo
 *      Modified for UltraRogue.  Removed all uses of standard I/O from
 *      data encryption routines.  This is most portable solution around
 *      a bug of limiting how many times a game may be saved.
 *
 * 03-Mar-85  Michael Mauldin (mlm) at Carnegie-Mellon University
 *      Modified for UltraRogue.  Allowed multiple encwrites to a file by
 *      removing lseek calls and computing checksum while reading.
 *
 * 20-Dec-82  Michael Mauldin (mlm) at Carnegie-Mellon University
 *      Created as a replacement for the encwrite/encread in
 *      Rogue 5.2, which are very easily broken.
 *
 *****************************************************************/

/* Constants for key generation */

#define OFFSET      667818L
#define MODULUS     894871L
#define MULT        2399L
#define ENCHAR      ((unsigned char) ((seed= ((seed*MULT+OFFSET)%MODULUS)) >> 10))

/* Constants for checksumming */

#define INITCK      1232531L
#define CKMOD       6506347L

/*****************************************************************
 * Encwrite: write a buffer to a file using data encryption
 *****************************************************************/

int
encwrite(char *start, long size, int outfd)
{
    unsigned char *buf_p, *end_p;
    int ch;
    long cksum = INITCK, cnt, seed;
    char buffer[512 * 20];

    ur_srandom((unsigned) time(NULL)); /* Build a random seed */
    seed = (ur_random() & 0x7fff);

    if (putword(seed, outfd) != sizeof(struct wb) ||   /* the random seed */
        putword(size, outfd) != sizeof(struct wb))     /* the file length */
        return(0);

    /* Now checksum, encrypt, and write out the buffer. */

    while (size)
    {
        buf_p = (unsigned char *) buffer;
        cnt = min(size, (long) sizeof(buffer));
        end_p = (unsigned char *) &buffer[cnt];

        while (buf_p < end_p)
        {
            cksum = ((cksum << 8) + (ch = (unsigned char) *start++)) % CKMOD;
            *buf_p++ = ch ^ ENCHAR;
        }

        if (write(outfd, buffer, cnt) != cnt)
            return(0);

        size -= cnt;
    }

    return(putword(cksum, outfd) == sizeof(struct wb)); /* the checksum */
}

/*****************************************************************
 * Encread: read a block of encrypted text from a file descriptor
 *****************************************************************/

int
encread(char *start, long size, int infd)
{
    int length, ch;
    long stored;
    long seed, cnt, cksum = INITCK;

    seed = getword(infd);
    stored = getword(infd);

    if ((length = read(infd, start, (int) min(size, stored))) > 0)
    {
        for (cnt = length; cnt--; )
        {
            ch = (unsigned char) (*start++ ^= ENCHAR);
            cksum = ((cksum << 8) + ch) % CKMOD;
        }

        if ((length == stored) && (getword(infd) != cksum))
        {
            fprintf(stderr, "Sorry, file has been touched.\n");

            while (length--)
                *--start = '\0';    /* Zero the buffer */
        }
    }

    return(length);
}

/*****************************************************************
 * putword: Write out an encoded int word
 *****************************************************************/

static int
putword(long word, int file)
{
    struct wb w;

    w.w1 = rand();
    w.w2 = rand();
    w.w3 = rand();
    w.w4 = w.w1 ^ w.w2 ^ w.w3 ^ word;

    return(write(file, (char *) &w, sizeof(w)));
}

/*****************************************************************
 * getword: Read in an encoded int word
 *****************************************************************/

static long
getword(int fd)
{
    struct wb w;

    if (read(fd, (char *) &w, sizeof(w)) == sizeof(w))
        return(w.w1 ^ w.w2 ^ w.w3 ^ w.w4);
    else
        return(0);
}
