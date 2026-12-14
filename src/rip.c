/*
 * Last Modified: Aug 14, 1993
 */

/*
 * File for the fun ends
 * Death or a total win
 *
 */

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/resource.h>
#include "rogue.h"

static struct sc_ent
{
    int sc_lvl;
    long    sc_score;
    char    sc_name[76];
    long    sc_gold;
    int sc_flags;
    int sc_level;
    short   sc_artifacts;
    short   sc_monster;
} top_ten[10];

static void wait_return(void);
static int  hold_sc(int fd);

static const char *rip[] =
{
    "                       __________",
    "                      /          \\",
    "                     /    REST    \\",
    "                    /      IN      \\",
    "                   /     PEACE      \\",
    "                  /                  \\",
    "                  |                  |",
    "                  |                  |",
    "                  |    killed by     |",
    "                  |                  |",
    "                  |       1993       |",
    "                 *|     *  *  *      | *",
    "       ________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______",
    0
};

int term_seen = FALSE;      /* a SIGTERM came as the game ended */

/*
    end_term()
        A SIGTERM that comes while the game is ending ends what is left
        of it, not the process: the player is no longer asked for
        anything, and the score is written as if the player had gone on
*/

static void
end_term(int sig)
{
    static int null = -1;

    if (sig == 0)           /* set up, ready for the signal */
        null = open("/dev/null", O_RDONLY);
    else
    {
        term_seen = TRUE;

        if (null >= 0)
            dup2(null, 0);  /* every read from now on ends */
    }
}

/*
    end_on_term()
        From here on, let a SIGTERM end the game's waits instead of the
        game, and let a hangup end them too: reads from a terminal that
        has gone end.  An interrupt or a quit typed at a wait does
        nothing.  Everything that ends a game calls this before its
        first wait for the player.
*/

static void
end_on_term(void)
{
    struct sigaction sa;
    static int done = FALSE;

    if (done)
        return;

    done = TRUE;
    signal(SIGHUP, SIG_IGN);    /* the score is still to be kept */
    signal(SIGINT, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    end_term(0);
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = end_term;   /* without SA_RESTART: reads end */
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);
}

/*
    death()
        Do something really fun when he dies
*/

void
death(int monst)
{
    const char **dp = rip;
    char *killer;
    struct tm   *lt;
    time_t  date;
    char    buf[80];

    if (is_wearing(R_RESURRECT) || rnd(wizard ? 3 : 67) == 0)
    {
        int die = TRUE;
        const char *why = NULL;

        if (resurrect-- == 0)
            why = "You've run out of lives.";
        else if (!save_resurrect(ring_value(R_RESURRECT)))
            why = "Your attempt to return from the grave fails.";
        else
        {
            struct linked_list  *item;
            struct linked_list  *next_item;
            struct object   *obj;
            int rm, flags, cnt, lost;
            coord   pos;

            die = FALSE;
            msg("You feel sudden warmth and then nothingness.");
            teleport();

            if (ring_value(R_RESURRECT) > 1 && rnd(10))
            {
                pstats.s_hpt = 2 * pstats.s_const;
                pstats.s_const = max(pstats.s_const - 1, 3);
            }
            else
            {
                for (item = pack; item != NULL; item = next_item)
                {
                    obj = OBJPTR(item);

                    if (obj->o_flags & ISOWNED || obj->o_flags & ISPROT)
                    {
                        next_item = next(item);
                        continue;
                    }

                    flags = obj->o_flags;
                    obj->o_flags &= ~ISCURSED;

                    if (obj == cur_armor)
                        cur_armor = NULL;

                    dropcheck(obj);
                    obj->o_flags = flags;
                    next_item = next(item);
                    rem_pack(obj);
                    item = make_item(obj);

                    if (obj->o_type == ARTIFACT)
                        has_artifact &= ~(1 << obj->o_which);

                    cnt = 0;

                    do
                    {
                        rm = rnd_room();
                        rnd_pos(&rooms[rm], &pos);
                    }
                    while(winat(pos.y, pos.x) != FLOOR && ++cnt <= 500);

                    if (cnt > 500)
                        pos = hero;

                    obj->o_pos = pos;
                    add_obj(item, obj->o_pos.y, obj->o_pos.x);
                }

                pstats.s_hpt = pstats.s_const;
                lost = roll(2, 2);
                pstats.s_const = max(pstats.s_const - lost, 3);
            }

            chg_str(roll(1, 4), TRUE, FALSE);
            pstats.s_lvl = max(pstats.s_lvl, 1);
            no_command += 2 + rnd(4);

            if (on(player, ISHUH))
                lengthen_fuse(unconfuse, rnd(8) + HUHDURATION);
            else
                light_fuse(unconfuse, 0, rnd(8) + HUHDURATION, AFTER);

            turn_on(player, ISHUH);
            light(&hero);
        }

        if (die)
        {
            end_on_term();

            if (mpos != 0)  /* a message already up waits for a space */
            {
                wmove(cw, 0, mpos);
                waddstr(cw, morestr);
                wrefresh(cw);
                rg_space();
                mpos = 0;
            }

            msg("%s", why);
            wmove(cw, mpos, 0);
            waddstr(cw, morestr);
            wrefresh(cw);
            rg_space();
        }
        else
            return;
    }

    end_on_term();              /* the hero is not coming back */

    time(&date);
    lt = localtime(&date);
    clear();
    wclear(cw);
    move(8, 0);

    while (*dp)
        printw("%s\n", *dp++);

    mvaddstr(14, 28 - ((strlen(whoami) + 1) / 2), whoami);
    sprintf(buf, "%d+%ld Points", pstats.s_lvl, pstats.s_exp);
    mvaddstr(15, 28 - ((strlen(buf) + 1) / 2), buf);
    killer = killname(monst,buf);
    mvaddstr(17, 28 - ((strlen(killer) + 1) / 2), killer);
    mvaddstr(18, 26, (sprintf(prbuf, "%4d", 1900 + lt->tm_year), prbuf));
    move(LINES - 1, 0);
    refresh();
    fflush(stdout);

    idenpack();

    if (in_flight != NULL)  /* what killed him is still in the air */
        discard(in_flight);

    score((long) pstats.s_exp, pstats.s_lvl, KILLED, monst);
    byebye();
}

/*
    score()
        figure score and post it.
*/

/*
    wait_return()
        Wait for return before going on with the scores, but give up
        when input has ended, so that the score is still kept.  The
        return is not one of the game's keys, so a game played back
        does not wait.
*/

static void
wait_return(void)
{
    int c, cnt = 0;

    if (rg_playing())
        return;

    while ((c = getch()) != '\n' && c != '\r')
        if (c == ERR && cnt++ > 100)
            return;
}

/*
    hold_sc()
        Lock the score file while the table is read and written back.
        The lock goes when the file is closed.  Anyone who can read the
        file can hold a lock on it too, so try for ten seconds, and say
        whether the lock was had.
*/

static int
hold_sc(int fd)
{
    struct flock fl;
    int tries;

    fl.l_type = F_WRLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start = 0;
    fl.l_len = 0;

    for (tries = 0; tries < 10; tries++)
    {
        if (fcntl(fd, F_SETLK, &fl) == 0)
            return(TRUE);

        sleep(1);
    }

    return(fcntl(fd, F_SETLK, &fl) == 0);
}

/*
    pack_worth()
        What the pack, and the Magic Purse of Yendor in it, are worth,
        counted as showpack() counts them into the purse
*/

static unsigned long
pack_worth(void)
{
    struct linked_list  *item;
    struct linked_list  *bag = NULL;
    struct object   *obj;
    unsigned long sum = 0;
    unsigned int worth;

    for (item = pack; item != NULL; item = next(item))
    {
        obj = OBJPTR(item);
        worth = get_worth(obj);
        sum += worth;

        if (obj->o_type == ARTIFACT && obj->o_which == TR_PURSE)
            bag = obj->o_bag;
    }

    for (item = bag; item != NULL; item = next(item))
    {
        worth = get_worth(OBJPTR(item));
        sum += worth;
    }

    return(sum);
}

/*
    go_on()
        Wait for the player under the last screens of a game whose
        score is written: return under the tombstone, the pack of a
        hero who died or quit, and, if leave is set, return once more
        before curses is left for the list of scores
*/

static void
go_on(int flags, int leave)
{
    char    *packend;

    if (flags == KILLED)
    {
        mvaddstr(LINES - 1, 0, retstr);
        refresh();
        fflush(stdout);
        wait_return();
        wrefresh(cw);
        refresh();
    }

    if (flags != WINNER && flags != TOTAL && flags != SCOREIT)
    {
        if (flags == CHICKEN)
            packend = "when you quit";
        else
            packend = "at your untimely demise";

        noecho();
        nl();
        refresh();
        showpack(packend);
    }

    if (!leave || flags == SCOREIT)
        return;

    mvaddstr(LINES - 1, 0, retstr);
    refresh();
    fflush(stdout);
    wait_return();
    clear();
    refresh();
    endwin();
}

void
score(long amount, int lvl, int flags, int monst) /*ARGSUSED*/
{
    struct sc_ent   *scp=NULL, *sc2=NULL;
    int i, unread, locked = TRUE;
    char    *why = "could not be read";
    char    *killer;
    char buf[1024];
    unsigned long gold = purse;
    struct rlimit lim;
    sigset_t set, oset;

    static const char *reason[] =
    {
        "killed",
        "quit",
        "a winner",
        "a total winner"
    };

    end_on_term();

    /*
     * Hold back the signals that would end the game, or cut short the
     * waits for the lock, until the table is written: no wait for the
     * player comes before then
     */

    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGHUP);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGQUIT);
    sigprocmask(SIG_BLOCK, &set, &oset);

    if (!rg_result(amount, flags, monst))
        mvaddstr(LINES - 2, 0, "Sorry, no record of this game could be written.");

    if (flags != WINNER && flags != TOTAL && flags != SCOREIT)
        gold += pack_worth();   /* as showpack() will count it */

    /* Open file and read list */

    if (fd_score == NULL)
    {
        sigprocmask(SIG_SETMASK, &oset, NULL);
        go_on(flags, FALSE);
        printf("No score file opened\n");
        return;
    }

    for (scp = top_ten; scp < &top_ten[10]; scp++)
    {
        scp->sc_lvl = 0L;
        scp->sc_score = 0L;

        for (i = 0; i < 76; i++)
            scp->sc_name[i] = rnd(255);

        scp->sc_gold = 0L;
        scp->sc_flags = rnd(10);
        scp->sc_level = rnd(10);
        scp->sc_monster = rnd(10);
        scp->sc_artifacts = 0;
    }

    if (!waswizard && flags != SCOREIT)
        locked = hold_sc(fileno(fd_score));

    fseek(fd_score, 0L, SEEK_SET);
    i = fread(top_ten, 1, sizeof(top_ten), fd_score);
    unread = ferror(fd_score) != 0;    /* a table not read is not written */

    if (!locked && !unread)            /* nor is one another game holds */
    {
        unread = TRUE;
        why = "was kept locked";
    }

    /*
     * Keep the entries read whole that hold a score, one of the four
     * flags and a killer the game knows, and take the rest for empty
     */

    for (scp = sc2 = top_ten; scp < &top_ten[10]; scp++)
        if ((char *) (scp + 1) - (char *) top_ten <= i &&
            scp->sc_score != 0 && scp->sc_flags >= 0 && scp->sc_flags <= 3 &&
            scp->sc_monster >= D_CLUMSY && scp->sc_monster <= nummonst + 1)
        {
            scp->sc_name[sizeof(scp->sc_name) - 1] = '\0';
            *sc2++ = *scp;
        }

    for (; sc2 < &top_ten[10]; sc2++)
    {
        sc2->sc_lvl = 0;
        sc2->sc_score = 0;
        sc2->sc_artifacts = 0;
    }

    sc2 = NULL;

    /* Insert player in list if need be */

    if (!waswizard && !unread)
    {
        for (scp = top_ten; scp < &top_ten[10]; scp++)
        {
            if (lvl > scp->sc_lvl)
                break;

            if (lvl == scp->sc_lvl && amount > scp->sc_score)
                break;
        }

        if (scp < &top_ten[10])
        {
            sc2 = &top_ten[9]; /* the last entry makes room */
/*
                for (sc2 = scp; sc2 < &top_ten[10]; sc2++)
                {
                    int match;

                    match = strcmp(sc2->sc_name, whoami) == 0;

                    if (match && sc2->sc_flags != WINNER)
                        break;
                }
*/

            while (sc2 > scp)
            {
                *sc2 = sc2[-1];
                sc2--;
            }
            scp->sc_lvl = lvl;
            scp->sc_artifacts = has_artifact;
            scp->sc_gold = gold;
            scp->sc_score = amount;
            strncpy(scp->sc_name, whoami, 76);
            scp->sc_name[75] = '\0';
            scp->sc_flags = flags;
            if (flags == WINNER)
                scp->sc_level = max_level;
            else
                scp->sc_level = level;
            scp->sc_monster = monst;

            sc2 = scp;
        }
    }

    /* Leave the table alone if a limit on the size of a file cuts it short */

    if (sc2 != NULL &&
        !(getrlimit(RLIMIT_FSIZE, &lim) == 0 && lim.rlim_cur < sizeof(top_ten)))
    {
        fseek(fd_score, 0L, SEEK_SET);
        /* Update the list file */
        fwrite(top_ten, sizeof(top_ten), 1, fd_score);
    }

    fclose(fd_score);  /* which lets go of the lock */
    fd_score = NULL;
    sigprocmask(SIG_SETMASK, &oset, NULL);
    go_on(flags, TRUE);

    /* Print the list */

    if (unread)
        printf("\nThe score file %s, and %s.\n", why,
            waswizard || flags == SCOREIT ? "is left as it is" :
            "this score is not in it");

    printf("\nTop Ten Adventurers:\nRank\tScore\tGold\tName\n");

    for (scp = top_ten; scp < &top_ten[10]; scp++)
    {
        if (scp->sc_score)
        {
            scp->sc_name[75] = '\0';

            for (i = 0; scp->sc_name[i] != '\0'; i++)
                if (scp->sc_name[i] < ' ' || scp->sc_name[i] > '~')
                    scp->sc_name[i] = '?';

            printf("%d\t%d+%ld\t%ld\t%s:", (int) (scp - top_ten + 1),
                   scp->sc_lvl,
                   scp->sc_score,
                   scp->sc_gold,
                   scp->sc_name);

            if (scp->sc_artifacts)
            {
                char  thangs[60];
                int   n;
                int   first = TRUE;

                thangs[0] = '\0';

                for (n = 0; n <= maxartifact; n++)
                {
                    if (scp->sc_artifacts & (1 << n))
                    {
                        if (strlen(thangs))
                            strcat(thangs, ", ");

                        if (first)
                        {
                            strcat(thangs, "retrieved ");
                            first = FALSE;
                        }

                        if (55 - strlen(thangs) < strlen(arts[n].ar_name))
                        {
                            printf("%s\n", thangs);
                            thangs[0] = '\0';
                        }
                        strcat(thangs, arts[n].ar_name);
                    }
                }

                if (strlen(thangs))
                    printf("\t\t\t%s,", thangs);

                putchar('\n');
            }

            printf("\t%s on level %d",reason[scp->sc_flags],scp->sc_level);

            if (scp->sc_flags == 0)
            {
                printf(" by");
                killer = killname(scp->sc_monster, buf);
                printf(" %s", killer);
            }

            putchar('\n');
        }
    }

}

void
total_winner(void)
{
    struct linked_list  *item;
    struct object   *obj;
    int worth, oldpurse;
    char    c;
    struct linked_list  *bag = NULL;

    end_on_term();
    clear();
    standout();
    addstr("                                                               \n");
    addstr("  @   @               @   @           @          @@@  @     @  \n");
    addstr("  @   @               @@ @@           @           @   @     @  \n");
    addstr("  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n");
    addstr("   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n");
    addstr("      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n");
    addstr("  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n");
    addstr("   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n");
    addstr("                                                               \n");
    addstr("     Congratulations, you have made it to the light of day!    \n");
    standend();
    addstr("\nYou have joined the elite ranks of those who have \n");
    addstr("escaped the Dungeons of Doom alive.  You journey home \n");
    addstr("and sell all your loot at a great profit.\n");
    addstr("The White Council approves the recommendation of\n");

    if (player.t_ctype == C_FIGHTER)
        addstr("the fighters guild and appoints you Lord Protector\n");
    else if (player.t_ctype == C_ASSASIN)
        addstr("the assassins guild and appoints you Master Murderer\n");
    else if (player.t_ctype == C_NINJA)
        addstr("the ninja guild and appoints you Shogun\n");
    else if (player.t_ctype == C_ILLUSION)
        addstr("the illusionists guild and appoints you Master Wizard\n");
    else if (player.t_ctype == C_MAGICIAN)
        addstr("the magicians guild and appoints you Master Wizard\n");
    else if (player.t_ctype == C_CLERIC)
        addstr("the temple priests and appoints you Master of the Flowers\n");
    else if (player.t_ctype == C_DRUID)
        addstr("the temple priests and appoints you Master of the Flowers\n");
    else if (player.t_ctype == C_RANGER)
        addstr("the rangers guild and appoints you Master Ranger\n");
    else if (player.t_ctype == C_PALADIN)
        addstr("the paladins guild and appoints you Master Paladin\n");
    else if (player.t_ctype == C_THIEF)
    {
        addstr("the thieves guild under protest and appoints you\n");
        addstr("Master of the Highways\n");
    }

    addstr("of the Land Between the Mountains.\n");
    mvaddstr(LINES - 1, 0, spacemsg);
    refresh();
    rg_space();
    clear();
    idenpack();
    oldpurse = purse;
    mvaddstr(0, 0, "   Worth  Item");

    for (c = 'a', item = pack; item != NULL; c++, item = next(item))
    {
        obj = OBJPTR(item);
        worth = get_worth(obj);
        purse += worth;

        if (obj->o_type == ARTIFACT && obj->o_which == TR_PURSE)
            bag = obj->o_bag;

        mvprintw(c - 'a' + 1, 0, "%c) %8d  %s", c,
             worth, inv_name(obj, UPPERCASE));
    }

    if (bag != NULL)
    {
        mvaddstr(LINES - 1, 0, morestr);
        refresh();
        rg_space();
        clear();
        mvprintw(0, 0, "Contents of the Magic Purse of Yendor:\n");

        for (c = 'a', item = bag; item != NULL; c++, item = next(item))
        {
            obj = OBJPTR(item);
            worth = get_worth(obj);
            whatis(item);
            purse += worth;
            mvprintw(c - 'a' + 1, 0, "%c) %8d %s\n", c,
                 worth, inv_name(obj, UPPERCASE));
        }
    }

    mvprintw(c - 'a' + 1, 0, "   %6d  Gold Pieces          ", oldpurse);
    refresh();

    if (has_artifact == 255)
        score((long) pstats.s_exp, pstats.s_lvl, TOTAL, 0);
    else
        score((long) pstats.s_exp, pstats.s_lvl, WINNER, 0);

    byebye();
}

char *
killname(int monst, char *buf)
{
    if (buf == NULL)
        return("A bug in UltraRogue #102");

    if (monst >= 0)
    {
        switch (monsters[monst].m_name[0])
        {
            case 'a':
            case 'e':
            case 'i':
            case 'o':
            case 'u':
                sprintf(buf, "an %s", monsters[monst].m_name);
                break;
            default:
                sprintf(buf, "a %s", monsters[monst].m_name);
        }

        return(buf);
    }
    else
        switch(monst)
        {
            case D_ARROW:
                strcpy(buf, "an arrow"); break;
            case D_DART:
                strcpy(buf, "a dart"); break;
            case D_BOLT:
                strcpy(buf, "a bolt"); break;
            case D_POISON:
                strcpy(buf, "poison"); break;
            case D_POTION:
                strcpy(buf, "a cursed potion"); break;
            case D_PETRIFY:
                strcpy(buf, "petrification"); break;
            case D_SUFFOCATION:
                strcpy(buf, "suffocation"); break;
            case D_INFESTATION:
                strcpy(buf, "a parasite"); break;
            case D_DROWN:
                strcpy(buf, "drowning"); break;
            case D_FALL:
                strcpy(buf, "falling"); break;
            case D_FIRE:
                strcpy(buf, "slow boiling in oil"); break;
            case D_SPELLFUMBLE:
                strcpy(buf, "a botched spell"); break;
            case D_DRAINLIFE:
                strcpy(buf, "a drain life spell"); break;
            case D_ARTIFACT:
                strcpy(buf, "an artifact of the gods"); break;
            case D_GODWRATH:
                strcpy(buf, "divine retribution"); break;
            case D_CLUMSY:
                strcpy(buf, "excessive clumsyness"); break;
            default:
                strcpy(buf, "stupidity"); break;
        }

    return(buf);
}

/*
    showpack()
        Display the contents of the hero's pack
*/

void
showpack(char *howso)
{
    char    *iname;
    unsigned int worth;
    int cnt, ch, oldpurse;
    struct linked_list  *item;
    struct object   *obj;
    struct linked_list  *bag = NULL;

    cnt = 1;
    clear();
    mvprintw(0, 0, "Contents of your pack %s:\n", howso);
    ch = 0;
    oldpurse = purse;
    purse = 0;

    for (item = pack; item != NULL; item = next(item))
    {
        obj = OBJPTR(item);
        worth = get_worth(obj);
        whatis(item);
        purse += worth;

        if (obj->o_type == ARTIFACT && obj->o_which == TR_PURSE)
            bag = obj->o_bag;

        iname = inv_name(obj, UPPERCASE);
        mvprintw(cnt, 0, "%d) %s\n", ch, iname);
        ch += 1;

        if (++cnt > LINES - 5 && next(item) != NULL)
        {
            cnt = 1;
            mvaddstr(LINES - 1, 0, morestr);
            refresh();
            rg_space();
            clear();
        }
    }

    if (bag != NULL)
    {
        mvaddstr(LINES - 1, 0, morestr);
        refresh();
        rg_space();
        clear();
        cnt = 1;
        ch = 0;

        mvprintw(0, 0, "Contents of the Magic Purse of Yendor %s:\n", howso);

        for (item = bag; item != NULL; item = next(item))
        {
            obj = OBJPTR(item);
            worth = get_worth(obj);
            whatis(item);
            purse += worth;
            mvprintw(cnt, 0, "%d) %s\n", ch, inv_name(obj, UPPERCASE));
            ch += 1;

            if (++cnt > LINES - 5 && next(item) != NULL)
            {
                cnt = 1;
                mvaddstr(LINES - 1, 0, morestr);
                refresh();
                rg_space();
                clear();
            }
        }
    }

    mvprintw(cnt + 1, 0, "Carrying %d gold pieces", oldpurse);
    mvprintw(cnt + 2, 0, "Carrying objects worth %lu gold pieces", purse);
    purse += oldpurse;
    refresh();
}

void
byebye(void)
{
    endwin();
    exit(0);
}

/*
    save_resurrect()
        chance of resurrection according to modifed D&D probabilities
*/

int
save_resurrect(int bonus)
{
    int need, adjust;

    adjust = pstats.s_const + bonus - luck;

    if (adjust > 17)
        return(TRUE);
    else if (adjust < 14)
        need = 5 * (adjust + 5);
    else
        need = 90 + 2 * (adjust - 13);

    return((int) roll(1, 100) < need);
}
