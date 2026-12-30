/*
 *   DPINOVA.C
 *
 *   NovaTrek 1.10 for The Major BBS 6.
 *   Warp through a galaxy of planets and starbases, trade, and fight the
 *   other captains and the synthoids.
 */

#include "gcomm.h"
#include "majorbbs.h"
#include "dos.h"
#include "math.h"
#include "filexfer.h"
#include "dpinova.h"
#include "novatrek.h"

FILE *catalog;                      /* DPINOVA.MCV                           */
BTVFILE *ship_file;                 /* DPINOVA1.DAT                          */
BTVFILE *cargo_file;                /* DPINOVA2.DAT                          */
BTVFILE *bank_file;                 /* DPINOVA3.DAT                          */
BTVFILE *planet_file;               /* DPINOVA4.DAT                          */
struct ship *ships;
struct ship tmp_ship;
struct cargo *cargoes;
struct cargo tmp_cargo;
struct bank *banks;
struct bank tmp_bank;
struct player *players;
struct msgque *queues;
struct planet *planets;
struct planet tmp_planet;
int our_number;
int num_synthoids;
int num_weapons;
int num_decoys;
int home_base;
int grow_base;
int grow_timer;
int me;
int num_players;
int missile_price;
int torpedo_price;
int decoy_price;
int laser_price;
int worker_price;
int pod_price;
int doctor_price;
int general_price;
int nav_price;
int comm_price;
int bomb_price;
int pdm_price;
int wait_queue[NQUEUE];
int wait_ticks[NQUEUE-1];
char line[120];
int num_planets;
int max_bases;
int max_players;
int max_synthoids;
int mail_sent;
int channels[20];
struct shpcls classes[NCLASS];

struct module dpinova={             /* module interface block                */
     "",                            /*    description, from DPINOVA.MDF      */
     NULL,                          /*    user logon supplemental routine    */
     game_input,                    /*    input routine if selected          */
     game_status,                   /*    status-input routine if selected   */
     NULL,                          /*    "injoth" routine for this module   */
     NULL,                          /*    user logoff supplemental routine   */
     hangup,                        /*    hangup (lost carrier) routine      */
     NULL,                          /*    midnight cleanup routine           */
     NULL,                          /*    delete-account routine             */
     shutdown_game                  /*    finish-up (sys shutdown) routine   */
};

int demo=0;                         /* 1=not activated                       */
int seed=3569;

void init__dpinova()
{
    int msgnum;
    int i;
    char *code;
    int count[GALWID][GALHGT];
    int secx;
    int secy;

    stzcpy(&dpinova, gmdnam("DPINOVA.MDF"), 25);
    our_number = register_module(&dpinova);
    catalog = opnmsg("DPINOVA.MCV");
    max_players = numopt(MAXUSER, 1, 10);
    max_synthoids = numopt(MAXSYNTH, 1, 30);
    if (max_players + max_synthoids > 32) {
        catastro("DPINOVA: MAXUSR + MAXSYN > 32! Check DPINOVA.MSG level 4!\a");
    }
    num_planets = numopt(MAXPLANT, 100, 600);
    max_bases = numopt(MAXPLNTS, 1, 100);
    missile_price = numopt(MISPRICE, 0, 32000);
    torpedo_price = numopt(TORPRICE, 0, 32000);
    decoy_price = numopt(DECPRICE, 0, 32000);
    laser_price = numopt(LASPRICE, 0, 32000);
    pod_price = numopt(PODPRICE, 0, 32000);
    worker_price = numopt(WORPRICE, 0, 32000);
    pdm_price = numopt(PDMPRICE, 0, 32000);
    bomb_price = numopt(BMPRICE, 0, 32000);
    doctor_price = numopt(DOCPRICE, 0, 32000);
    general_price = numopt(GENPRICE, 0, 32000);
    nav_price = numopt(NAVPRICE, 0, 32000);
    comm_price = numopt(COMPRICE, 0, 32000);
    msgnum = CLASS01;
    for (i = 0; i <= NCLASS - 1; i++) {
        stzcpy(classes[i].name, stgopt(msgnum++), 12);
        classes[i].price = lngopt(msgnum++, 0L, 10000000L);
        classes[i].shields = numopt(msgnum++, 0, 100);
        classes[i].phasers = numopt(msgnum++, 0, 100);
        classes[i].cloak = numopt(msgnum++, 0, 1);
        classes[i].damage = numopt(msgnum++, 0, 10);
        classes[i].warp = numopt(msgnum++, 1, 50);
        classes[i].missiles = numopt(msgnum++, 0, 250);
        classes[i].torps = numopt(msgnum++, 0, 250);
        classes[i].decoys = numopt(msgnum++, 0, 250);
        classes[i].workers = numopt(msgnum++, 0, 32000);
        classes[i].lasers = numopt(msgnum++, 0, 250);
        classes[i].bombs = numopt(msgnum++, 0, 500);
        classes[i].accel = numopt(msgnum++, 1, 25);
        classes[i].tract = numopt(msgnum++, 0, 32000);
        classes[i].pods = numopt(msgnum++, 0, 100);
        classes[i].pdms = numopt(msgnum++, 0, 500);
        classes[i].crew = 0;
        classes[i].crew += ynopt(msgnum++);
        classes[i].crew += ynopt(msgnum++) << 1;
        classes[i].crew += ynopt(msgnum++) << 2;
        classes[i].crew += ynopt(msgnum++) << 3;
        classes[i].crew += ynopt(msgnum++) << 4;
    }
    ships = alcmem((max_players + max_synthoids + NWEAPON) * sizeof(struct ship));
    setmem(ships, (max_players + max_synthoids + NWEAPON) * sizeof(struct ship), 0);
    cargoes = alcmem((max_players + max_synthoids) * sizeof(struct cargo));
    setmem(cargoes, (max_players + max_synthoids) * sizeof(struct cargo), 0);
    banks = alcmem((max_players + max_synthoids) * sizeof(struct bank));
    setmem(banks, (max_players + max_synthoids) * sizeof(struct bank), 0);
    players = alcmem((max_players + max_synthoids + NWEAPON) * sizeof(struct player));
    setmem(players, (max_players + max_synthoids + NWEAPON) * sizeof(struct player), 0);
    queues = alcmem(max_players * sizeof(struct msgque));
    setmem(queues, max_players * sizeof(struct msgque), 0);
    planets = alcmem(num_planets * sizeof(struct planet));
    setmem(planets, num_planets * sizeof(struct planet), 0);
    code = stgopt(ACTCODE);
    if (!valid_code(code)) {
        demo = 1;
        shocst("DPINOVA: Invalid Activation Code", "Contact DataSafe at 505-294-4980");
    }
    ship_file = opnbtv("dpinova1.dat", sizeof(struct ship));
    cargo_file = opnbtv("dpinova2.dat", sizeof(struct cargo));
    bank_file = opnbtv("dpinova3.dat", sizeof(struct bank));
    planet_file = opnbtv("dpinova4.dat", sizeof(struct planet));
    home_base = random_to(num_planets) - 1;
    grow_base = random_to(num_planets) - 1;
    if (obtbtv(planets, 0L, 5, 12)) {
        if (planets->type == HOMEBASE) {
            home_base = 0;
        }
        if (planets->growing == 1) {
            grow_base = 0;
        }
        for (i = 1; i < num_planets; i++) {
            if (qnpbtv(56)) {
                gabbtv(&planets[i], absbtv(), 5);
                if (planets[i].type == HOMEBASE) {
                    home_base = i;
                    if (planets[i].bombs == 0 || planets[i].pdms == 0) {
                        planets[i].bombs = 32767;
                        planets[i].pdms = 32767;
                    }
                }
                if (planets[i].type == STARBASE) {
                    if (planets[i].shields < 100) {
                        planets[i].shields = 100;
                    }
                    if (sameas(planets[i].owner, "Nobodyown")) {
                        planets[i].down = 1;
                    }
                }
                if (planets[i].growing == 1) {
                    grow_base = i;
                }
            }
        }
    } else {
        setmem(count, sizeof(count), 0);
        shocst("DPINOVA: Initializing Galaxy...", "System may pause during init");
        for (i = 0; i < num_planets; i++) {
            setmem(&planets[i], sizeof(struct planet), 0);
            planets[i].number = i;
            do {
                secx = random_to(GALWID);
                secy = random_to(GALHGT);
            } while (count[secx][secy] > 3);
            count[secx][secy]++;
            planets[i].secx = secx;
            planets[i].secy = secy;
            planets[i].ypos = random_to(SECSIZ);
            planets[i].xpos = random_to(SECSIZ);
            planets[i].pdms = 0;
            planets[i].down = 1;
            if (i == grow_base) {
                planets[i].growing = 1;
            }
            if (i != home_base) {
                strcpy(planets[i].name, "Unwanted ");
                strcpy(planets[i].owner, "Nobodyown");
                strcpy(planets[i].passwd, "none");
                planets[i].type = random_to(2);
                planets[i].type--;
                if (planets[i].type == STARBASE) {
                    planets[i].pods = random_to(5);
                    planets[i].missiles = random_to(5);
                    planets[i].torps = random_to(5);
                    planets[i].decoys = random_to(5);
                    planets[i].workers = (long)random_to(3500);
                    planets[i].shields = 30;
                } else {
                    planets[i].workers = (long)random_to(1500);
                    planets[i].shields = 0;
                }
            } else {
                strcpy(planets[i].name, "Galactica");
                strcpy(planets[i].owner, "Cosanoids");
                strcpy(planets[i].passwd, "none");
                planets[i].lasers = planets[i].pods = planets[i].missiles = planets[i].torps = 32000;
                planets[i].workers = 1800000000L;
                planets[i].decoys = 32000;
                planets[i].type = HOMEBASE;
                planets[i].dolcar = 1800000000L;
                planets[i].shields = 0;
                planets[i].tax = 10;
                planets[i].bombs = planets[i].pdms = 32000;
            }
            insbtv(&planets[i]);
        }
    }
    grow_timer = 0;
    num_players = 0;
    for (i = 0; i < max_players; i++) {
        channels[i] = -1;
    }
    for (i = 0; i <= 6; i++) {
        wait_ticks[i] = -1;
        wait_queue[i] = -1;
    }
    rtkick(3, warp_tick);
    rtkick(5, move_weapons);
    rtkick(7, move_ships);
    rtkick(9, slow_tick);
    rtkick(11, combat_tick);
}

void hangup()
{
    int usn;

    leave_queue(usrnum);
    for (usn = 0; usn < max_players; usn++) {
        if (channels[usn] == usrnum) {
            leave_galaxy(usn);
            free_player(usn);
        }
    }
}

void leave_galaxy(int usn)
{
    int taken;

    if (our_state() == user[usrnum].state) {
        close_story(usn);
        btutrg(usrnum, 0);
        if (user[usrnum].substt == ST_PLAY) {
            sprintf(line, "Ship %s just warped out of this galaxy!", spr("%c", usn + 'A'));
            broadcast(line, usn);
            taken = sector_taken(usn, ships[usn].secx, ships[usn].secy);
            if (taken == 0 && in_galaxy(ships[usn].secx, ships[usn].secy)) {
                set_color(2, 0);
                put_at(ships[usn].secy + 2, ships[usn].secx + ships[usn].secx + 1, "Ü");
                show_sector(-1, 0, usn);
                home_cursors(-1, 0);
            }
            taken = square_taken(usn, players[usn].scanx, players[usn].scany);
            if (taken == 0 && on_scanner(players[usn].scanx, players[usn].scany)) {
                set_color(0, 0);
                put_at(players[usn].scany + 2, players[usn].scanx + 24, " ");
                show_sector(usn, 1, usn);
                home_cursors(usn, 1);
            } else if (players[usn].overlap != -1) {
                set_color(0, 0);
                put_at(players[usn].scany + 2, players[usn].scanx + 24, spr("%c", players[usn].overlap + 'A'));
                show_sector(usn, 1, usn);
                home_cursors(usn, 1);
            }
            players[usn].flags &= ~(PF_INGAME | PF_NOENERGY);
            save_player(usn);
        }
    }
}

void shutdown_game()
{
    clsmsg(catalog);
    clsbtv(ship_file);
    clsbtv(cargo_file);
    clsbtv(bank_file);
    clsbtv(planet_file);
}

int game_input()
{
    int i;
    int count;

    usrptr->flags |= X2MAIN;
    setmbk(catalog);
    if (demo) {
        prfmsg(NORUN);
        return(0);
    }
    switch (usrptr->substt) {
    case ST_ENTER:
        close_ranks();
        if (num_players < max_players) {
            if (usrnum == wait_queue[0]) {
                wait_queue[0] = -1;
                wait_ticks[0] = -1;
                close_ranks();
            } else if (queue_length() > 0) {
                for (i = 0; i < 6; i++) {
                    if (wait_queue[i] == usrnum) {
                        prfmsg(GAALLST);
                        show_queue();
                        return(0);
                    }
                }
                if ((count = queue_length()) < 6) {
                    wait_queue[count] = usrnum;
                    wait_ticks[count] = -1;
                    close_ranks();
                    prfmsg(GAONLST);
                    show_queue();
                    return(0);
                }
                prfmsg(GALSTFUL);
                show_queue();
                return(0);
            }
        } else {
            for (i = 0; i < 6; i++) {
                if (wait_queue[i] == usrnum) {
                    prfmsg(GAALLST);
                    show_queue();
                    return(0);
                }
            }
            if ((count = queue_length()) < 6) {
                wait_queue[count] = usrnum;
                wait_ticks[count] = -1;
                close_ranks();
                prfmsg(GAONLST);
                show_queue();
                return(0);
            }
            prfmsg(GALSTFUL);
            show_queue();
            return(0);
        }
        if (num_players < max_players) {
            seat_player();
        }
        raw_output(me);
        show_text(NOVAMNU, me);
        usrptr->substt = ST_MENU;
        break;
    case ST_MENU:
        me = find_player(usrnum);
        if (!main_menu()) {
            restore_output(usrnum);
            close_story(me);
            free_player(me);
            usrptr->flags &= ~NOINJO;
            return(0);
        }
        break;
    case ST_PLAY:
        me = find_player(usrnum);
        prf("\x1b[2J");
        draw_galaxy(me);
        show_text(NOVASCR2, me);
        show_panel(me);
        announce(me);
        prompt("", me);
        set_keys(usrnum, KEYS_SHIP);
        break;
    case ST_RETURN:
        me = find_player(usrnum);
        usrptr->substt = ST_MENU;
        show_text(NOVAMNU, me);
        break;
    case ST_PICK:
        me = find_player(usrnum);
        pick_ship();
        break;
    case ST_PAUSED:
        me = find_player(usrnum);
        if (sameas(margv[0], "x") || sameas(margv[0], "exit")) {
            close_story(me);
            usrptr->substt = ST_MENU;
            show_text(NOVAMNU, me);
        } else {
            usrptr->substt = ST_STORY;
            players[me].nlines = 0;
            btuinj(usrnum, CYCLE);
            prf("\r");
            flush_text(me);
        }
        break;
    case ST_NEWCAP:
        me = find_player(usrnum);
        enter_game(me);
        break;
    }
    return(1);
}

int main_menu()
{
    int i;
    int column;
    char shpkey[SHKSIZ];
    int count;
    int n;

    if (sameas(margv[0], "x")) {
        return(0);
    }
    if (sameas(margv[0], "p")) {
        players[me].inmode = IN_NONE;
        players[me].view = 0;
        players[me].panel = 1;
        players[me].cmd = CMD_WARP;
        queues[me].count = queues[me].next = players[me].lastmsg = 0;
        players[me].lock = -1;
        players[me].flags = players[me].dspflg = 0;
        players[me].flags |= PF_INGAME;
        players[me].newhead = random_to(359);
        players[me].ncmds = 0;
        players[me].newwarp = players[me].accel = 0;
        for (i = 0; i < 8; i++) {
            players[me].timers[i] = 0;
        }
        setbtv(bank_file);
        if (!obtbtv(&banks[me], usaptr->userid, 0, 5)) {
            setmem(&banks[me], 30, 0);
            strcpy(banks[me].userid, usaptr->userid);
            for (i = 0; i < NSHIPS; i++) {
                banks[me].ships[i] = -1;
            }
            banks[me].ships[0] = 1;
            if (!count_bases(me)) {
                banks[me].dolcar = 100000L;
            } else {
                banks[me].dolcar = 5000L;
            }
            banks[me].score = 0L;
            insbtv(&banks[me]);
            setmem(shpkey, SHKSIZ, 0);
            sprintf(shpkey, "%s0", usaptr->userid);
            new_ship(me, 0, shpkey);
            show_text(NEWPL1, me);
            show_text(NEWPL2, me);
            players[me].shipno = 0;
            usrptr->substt = ST_NEWCAP;
        } else {
            for (i = 0, n = 0; i < NSHIPS; i++) {
                if (banks[me].ships[i] != -1) {
                    n++;
                }
            }
            if (n == 1) {
                setmem(shpkey, SHKSIZ, 0);
                sprintf(shpkey, "%s%d", usaptr->userid, first_ship());
                setbtv(ship_file);
                if (!obtbtv(&ships[me], shpkey, 0, 5)) {
                    catastro("NovaTrek: Player record missing (%s). Can't continue.", shpkey);
                } else {
                    setbtv(cargo_file);
                    if (!obtbtv(&cargoes[me], shpkey, 0, 5)) {
                        catastro("NovaTrek: Player record missing (%s). Can't continue.", shpkey);
                    } else {
                        players[me].shipno = first_ship();
                        enter_game(me);
                    }
                }
            } else {
                prf("\r\rPlease select a ship to use from the following list:\r\r");
                prf("#    Class             #    Class\r");
                prf("===================================\r");
                flush_text(me);
                for (i = 0, column = 0; i < 20; i++) {
                    setmem(shpkey, SHKSIZ, 0);
                    sprintf(shpkey, "%s%d", usaptr->userid, i);
                    setbtv(ship_file);
                    if (obtbtv(&tmp_ship, shpkey, 0, 5)) {
                        if (column == 0) {
                            prf("%-2d   %-10s        ", i + 1, classes[tmp_ship.class].name);
                            flush_text(me);
                            column = 1;
                        } else {
                            prf("%-2d   %-10s\r", i + 1, classes[tmp_ship.class].name);
                            flush_text(me);
                            column = 0;
                        }
                    }
                }
                usrptr->substt = ST_PICK;
                prf("\r\rPlease enter a ship number: ");
                flush_text(me);
            }
        }
    } else if (sameas(margv[0], "i")) {
        restore_output(usrnum);
        listing("DPINOVA.DOC", manual_done);
    } else if (sameas(margv[0], "y")) {
        list_bases(me);
    } else if (sameas(margv[0], "h")) {
        setbtv(bank_file);
        show_text(GALTOP2, me);
        if (obtbtv(&tmp_bank, 0L, 1, 13) == 1) {
            for (i = 0, count = 0; i < NSHIPS; i++) {
                if (tmp_bank.ships[i] != -1) {
                    count++;
                }
            }
            prf("%-30s   %s   %-2d\r", tmp_bank.userid, spr("%-7ld", tmp_bank.score), count);
            for (i = 0; i < 15; i++) {
                if (qnpbtv(57)) {
                    gabbtv(&tmp_bank, absbtv(), 1);
                    for (n = 0, count = 0; n < NSHIPS; n++) {
                        if (tmp_bank.ships[n] != -1) {
                            count++;
                        }
                    }
                    prf("%-30s   %s   %-2d\r", tmp_bank.userid, spr("%-7ld", tmp_bank.score), count);
                    outprf(usrnum);
                }
            }
        }
        show_text(ENDGA, me);
        usrptr->substt = ST_RETURN;
    } else {
        show_text(NOVAMNU, me);
    }
    return(1);
}

void pick_ship()
{
    int number;
    char shpkey[SHKSIZ];

    number = atoi(margv[0]);
    if (sameas(margv[0], "x") || sameas(margv[0], "exit") || margc == 0) {
        show_text(NOVAMNU, me);
        usrptr->substt = ST_MENU;
    } else {
        number--;
        if (number < 0 || number > 19) {
            prf("\rShip number out of range, Sir!\r");
            prf("\rPlease enter a ship number: ");
            flush_text(me);
        } else {
            setmem(shpkey, SHKSIZ, 0);
            sprintf(shpkey, "%s%d", usaptr->userid, number);
            setbtv(ship_file);
            if (!obtbtv(&ships[me], shpkey, 0, 5)) {
                prf("\rShip does not exist, Sir! Need glasses?\r");
                prf("\rPlease enter a ship number: ");
                flush_text(me);
            } else {
                setbtv(cargo_file);
                if (!obtbtv(&cargoes[me], shpkey, 0, 5)) {
                    prf("\rShip is corrupted. Contact Sysop!!\r");
                    prf("\rPlease enter a ship number: ");
                    flush_text(me);
                } else {
                    players[me].shipno = number;
                    enter_game(me);
                }
            }
        }
    }
}

void new_ship(int usn, int class, char *shpkey)
{
    struct ship *shp;
    struct cargo *crg;

    shp = &ships[usn];
    crg = &cargoes[usn];
    setbtv(ship_file);
    if (!obtbtv(&ships[usn], shpkey, 0, 5)) {
        setmem(shp, SHKSIZ, 0);
        strcpy(shp->key, shpkey);
        shp->secx = planets[home_base].secx;
        shp->secy = planets[home_base].secy;
        shp->ypos = random_to(SECSIZ);
        shp->xpos = random_to(SECSIZ);
        shp->class = class;
        shp->warp = 0;
        shp->heading = random_to(359);
        shp->damage = 0;
        shp->phasers = classes[shp->class].phasers * 20;
        shp->flags = 0;
        shp->flags |= SF_NEW;
        shp->crew = 0;
        shp->crew = CREW_CAPTAIN | CREW_NAV;
        shp->energy = 28000;
        shp->pods = 2;
        crg->fuse = 0;
        shp->torps = shp->missiles = shp->decoys = crg->pdms = crg->bombs = 0;
        insbtv(&ships[usn]);
    }
    setbtv(cargo_file);
    if (!obtbtv(&cargoes[usn], shpkey, 0, 5)) {
        setmem(crg, SHKSIZ, 0);
        strcpy(crg->key, shpkey);
        crg->focus = 5;
        insbtv(&cargoes[usn]);
    }
}

int list_bases(int usn)
{
    int i;

    if (count_bases(usn) > 0) {
        prf("\r\rYou own the following planets/starbases, Sir:\r\r");
        flush_text(usn);
        prf("Name         Location      Type\r");
        prf("-----------------------------------\r");
        for (i = 0; i < num_planets; i++) {
            if (sameas(planets[i].owner, usaptr->userid)) {
                prf("%-9s     %-2d,%-2d        %s\r", planets[i].name, planets[i].secx, planets[i].secy,
                    planets[i].type == STARBASE ? "Starbase" : "Planet");
                flush_text(usn);
            }
        }
    } else {
        prf("\r\rYou don't own any planets or starbases, Sir!\r");
        flush_text(usn);
    }
    show_text(ENDGA, usn);
    usrptr->substt = ST_RETURN;
    return(1);
}

void enter_game(int usn)
{
    struct player *plr;

    plr = &players[usn];
    prf("\x1b[2J");
    plr->flags |= PF_NOPANEL;
    draw_galaxy(usn);
    show_text(NOVASCR2, usn);
    show_panel(usn);
    announce(usn);
    prompt("", usn);
    plr->flags &= ~PF_NOPANEL;
    set_keys(usn, KEYS_SHIP);
    user[channels[usn]].substt = ST_PLAY;
}

int random_to(int limit)
{
    return(rand() % limit + 1);
}

long random_long(unsigned long limit)
{
    union REGS regs;

    regs.h.ah = 0x2C;
    int86(0x21, &regs, &regs);
    seed = seed + seed * (regs.h.dh + 1) * (regs.h.dl + 1) + regs.h.dl;
    return(abs(seed) % limit + 1);
}

void prompt(char *text, int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE && can_see(usn, usn) && usn < max_players) {
        setmem(queues[usn].prompt, MSGLEN, 0);
        strcpy(queues[usn].prompt, text);
        set_color(7, 0);
        put_at(16, 2, text);
        prf("\x1b[K");
        flush_text(usn);
    }
}

void add_message(char *text, int usn)
{
    int last;

    if (can_see(usn, usn) && usn < max_players) {
        if ((last = queues[usn].count) + 1 <= 15) {
            setmem(&queues[usn].msg[last], 80, 0);
            memcpy(&queues[usn].msg[queues[usn].count], text, strlen(text));
            queues[usn].count++;
        }
    }
}

void put_at(int row, int col, char *text)
{
    prf("\x1b[%d;%dH%s", row, col, text);
}

void set_color(int fore, int back)
{
    prf("\x1b[0;1;3%d;4%dm", fore, back);
}

void blank_field(int row, int col, int back, int width)
{
    int i;

    prf("\x1b[%d;%dH", row, col);
    prf("\x1b[0;1;37;4%dm", back);
    for (i = 0; i < width; i++) {
        prf(" ");
    }
    prf("\x1b[%d;%dH", row, col);
}

void draw_galaxy(int usn)
{
    int i;
    int taken;
    int x;
    int y;
    struct ship *other;
    struct ship *shp;

    shp = &ships[usn];
    usrptr->flags |= NOINJO;
    show_text(NOVASCR1, usn);
    for (i = 0, other = ships; i < max_players + num_synthoids; i++, other++) {
        if (can_see(i, i) && !is_cloaked(i) && i != usn) {
            x = other->secx;
            y = other->secy;
            if (in_galaxy(x, y)) {
                set_color(1, 0);
                put_at(y + 2, x + x + 1, "Ü");
                flush_text(usn);
            }
        }
    }
    taken = square_taken(usn, shp->secx, shp->secy);
    if (taken == 0) {
        set_color(0, 0);
        put_at(shp->secy + 2, shp->secx + 24, spr("%c", usn + 'A'));
        show_sector(usn, 1, usn);
    }
    x = shp->secx;
    y = shp->secy;
    change_sector(x, y, x, y, usn);
}

void broadcast(char *text, int usn)
{
    int i;

    for (i = 0; i < max_players; i++) {
        if (can_see(i, i) && i != usn) {
            if (can_see(i, usn) && ships[i].crew & CREW_COMM) {
                mail_sent = 1;
                add_message(text, i);
            } else {
                mail_sent = 0;
                add_message("Garbled message intercepted: need COMM to translate, Sir!", i);
            }
        }
    }
}

int command_key(usn, key)
int usn;
char key;
{
    int value;
    struct ship *shp;
    struct bank *cap;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    cap = &banks[usn];
    plr->key = key;
    if (plr->inmode == IN_NUMBER && key != '\r') {
        number_key(usn);
    } else if (plr->inmode == IN_TARGET) {
        target_key(usn);
    } else if (plr->inmode == IN_TEXT && key != '\r') {
        text_key(usn);
    } else {
        switch (key) {
        case '\r':
            value = atoi(plr->input);
            if (plr->inmode == IN_NUMBER && strlen(plr->input) > 0) {
                plr->inmode = IN_NONE;
                prompt("", usn);
                switch (plr->cmd) {
                case CMD_WARP:
                    queue_command(usn, CMD_WARP);
                    break;
                case CMD_TURN:
                    queue_command(usn, CMD_TURN);
                    break;
                case CMD_SETPHASER:
                    queue_command(usn, CMD_SETPHASER);
                    break;
                case CMD_ASKMOVE:
                    plr->chgpln = value;
                    queue_command(usn, CMD_ASKMOVEX);
                    break;
                case CMD_ASKMOVEX:
                    plr->chgx = value;
                    queue_command(usn, CMD_ASKMOVEY);
                    break;
                case CMD_ASKMOVEY:
                    plr->chgy = value;
                    queue_command(usn, CMD_MOVEPLANET);
                    break;
                }
            } else if (plr->inmode == IN_TEXT && strlen(plr->input) > 0) {
                plr->inmode = IN_NONE;
                prompt("", usn);
                switch (plr->cmd) {
                case CMD_HAIL:
                    sprintf(line, "%s: %s", cap->userid, plr->input);
                    mail_sent = 1;
                    broadcast(line, usn);
                    add_message("Message sent, Sir!", usn);
                    break;
                case CMD_ASKPASS:
                    setmem(queues[usn].passwd, NAMLEN, 0);
                    strcpy(queues[usn].passwd, plr->input);
                    queue_command(usn, CMD_PASS);
                    break;
                }
            }
            break;
        case 'W':
        case 'w':
            queue_command(usn, CMD_ASKWARP);
            break;
        case '1':
            queue_command(usn, CMD_ASKTURN);
            break;
        case 'Z':
        case 'z':
            queue_command(usn, CMD_SWSCAN);
            break;
        case '9':
            queue_command(usn, CMD_ASKSCAN);
            break;
        case 'L':
        case 'l':
            queue_command(usn, CMD_ASKLOCK);
            break;
        case '2':
            queue_command(usn, CMD_ASKPHASER);
            break;
        case 'P':
        case 'p':
            queue_command(usn, CMD_PHASER);
            break;
        case 'S':
        case 's':
            queue_command(usn, CMD_SHIELDS);
            break;
        case 'C':
        case 'c':
            queue_command(usn, CMD_CLOAK);
            break;
        case '.':
            if (shp->crew & CREW_NAV) {
                queue_command(usn, CMD_RIGHT);
            }
            break;
        case ',':
            if (shp->crew & CREW_NAV) {
                queue_command(usn, CMD_LEFT);
            }
            break;
        case 'T':
        case 't':
            queue_command(usn, CMD_ASKTORPEDO);
            break;
        case 'M':
        case 'm':
            queue_command(usn, CMD_ASKMISSILE);
            break;
        case 'D':
        case 'd':
            queue_command(usn, CMD_DECOYS);
            break;
        case 'N':
        case 'n':
            if (is_sysop(me)) {
                queue_command(usn, CMD_ASKMOVE);
            }
            break;
        case 'O':
        case 'o':
            queue_command(usn, CMD_ASKORBIT);
            break;
        case 'B':
        case 'b':
            queue_command(usn, CMD_ASKPASS);
            break;
        case 'H':
        case 'h':
            queue_command(usn, CMD_ASKHAIL);
            break;
        case 'X':
        case 'x':
            queue_command(usn, CMD_EXIT);
            break;
        case '!':
            queue_command(usn, CMD_DESTRUCT);
            break;
        case '?':
            queue_command(usn, CMD_HELP);
            break;
        case 'U':
        case 'u':
            queue_command(usn, CMD_USERS);
            break;
        case 'R':
        case 'r':
            queue_command(usn, CMD_REDRAW);
            break;
        case '%':
            queue_command(usn, CMD_DIE);
            break;
        default:
            beep(usn);
        }
    }
    return(0);
}

int orbit_key(usn, key)
int usn;
char key;
{
    struct player *plr;

    plr = &players[usn];
    plr->key = key;
    if (plr->inmode == IN_TEXT && key != '\r') {
        text_key(usn);
    } else if (plr->inmode == IN_TARGET) {
        target_key(usn);
    } else {
        switch (key) {
        case '\r':
            if (plr->inmode == IN_TEXT && strlen(plr->input) > 0) {
                plr->inmode = IN_NONE;
                prompt("", usn);
                switch (plr->cmd) {
                case CMD_ASKTRDPASSWD:
                    setmem(queues[usn].passwd, NAMLEN, 0);
                    strcpy(queues[usn].passwd, plr->input);
                    queue_command(usn, CMD_TRDPASSWD);
                    break;
                }
            }
            break;
        case 'X':
        case 'x':
            queue_command(usn, CMD_EXIT);
            break;
        case 'D':
        case 'd':
            queue_command(usn, CMD_DOCK);
            break;
        case 'T':
        case 't':
            if (planets[plr->orbit].type == STARBASE || planets[plr->orbit].type == HOMEBASE) {
                queue_command(usn, CMD_TRADE);
            } else {
                beep(usn);
            }
            break;
        case 'A':
        case 'a':
            if (planets[plr->orbit].type != HOMEBASE && !sameas(planets[plr->orbit].owner, "Nobodyown") && !sameas(planets[plr->orbit].owner, banks[usn].userid)) {
                queue_command(usn, CMD_ATTACK);
            } else {
                beep(usn);
            }
            break;
        case 'R':
        case 'r':
            queue_command(usn, CMD_LEAVEORBIT);
            break;
        default:
            beep(usn);
        }
    }
    return(0);
}

int dock_key(usn, key)
int usn;
char key;
{
    struct player *plr;

    plr = &players[usn];
    plr->key = key;
    if (plr->inmode == IN_NUMBER && key != '\r') {
        number_key(usn);
    } else if (plr->inmode == IN_TARGET) {
        target_key(usn);
    } else if (plr->inmode == IN_TEXT && key != '\r') {
        text_key(usn);
    } else {
        switch (key) {
        case '\r':
            if (plr->inmode == IN_TEXT && strlen(plr->input) > 0) {
                plr->inmode = IN_NONE;
                prompt("", usn);
                switch (plr->cmd) {
                case CMD_SETPASSWD:
                    setmem(queues[usn].passwd, NAMLEN, 0);
                    strcpy(queues[usn].passwd, plr->input);
                    queue_command(usn, CMD_PASSWD2);
                    break;
                case CMD_PASSWD2:
                    queue_command(usn, CMD_SETPASSWD);
                    break;
                case CMD_ASKNAME:
                    queue_command(usn, CMD_SETNAME);
                    break;
                }
            } else if (plr->inmode == IN_NUMBER && strlen(plr->input) > 0) {
                plr->inmode = IN_NONE;
                prompt("", usn);
                switch (plr->cmd) {
                case CMD_SETTAX:
                    queue_command(usn, CMD_SETTAX);
                    break;
                case CMD_ASKTRANSFER:
                    queue_command(usn, CMD_TRANSFER);
                    break;
                case CMD_ASKDEPOSIT:
                    queue_command(usn, CMD_DEPOSIT);
                    break;
                case CMD_ASKWITHDRAW:
                    queue_command(usn, CMD_WITHDRAW);
                    break;
                }
            }
            break;
        case 'X':
        case 'x':
            queue_command(usn, CMD_EXIT);
            break;
        case 'R':
        case 'r':
            queue_command(usn, CMD_ORBITMENU);
            break;
        case 'P':
        case 'p':
            queue_command(usn, CMD_ASKPASSWD);
            break;
        case 'A':
        case 'a':
            queue_command(usn, CMD_ASKTAX);
            break;
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        case 'D':
        case 'E':
        case 'F':
        case 'G':
        case 'H':
        case 'I':
        case 'd':
        case 'e':
        case 'f':
        case 'g':
        case 'h':
        case 'i':
            plr->orbkey = key;
            queue_command(usn, CMD_ASKTRANSFER);
            break;
        case 'B':
        case 'b':
            queue_command(usn, CMD_ASKBANK);
            break;
        case 'N':
        case 'n':
            queue_command(usn, CMD_ASKNAME);
            break;
        case 'S':
        case 's':
            if (planets[plr->orbit].type == STARBASE) {
                switch_base_shields(usn);
            } else {
                beep(usn);
            }
            break;
        default:
            beep(usn);
        }
    }
    return(0);
}

int trade_key(usn, key)
int usn;
char key;
{
    struct player *plr;

    plr = &players[usn];
    plr->key = key;
    if (plr->inmode == IN_NUMBER && key != '\r') {
        number_key(usn);
    } else if (plr->inmode == IN_TARGET) {
        target_key(usn);
    } else {
        switch (key) {
        case '\r':
            if (plr->inmode == IN_NUMBER && strlen(plr->input) > 0) {
                plr->inmode = IN_NONE;
                prompt("", usn);
                switch (plr->cmd) {
                case CMD_ASKBUY:
                    queue_command(usn, CMD_BUY);
                    break;
                }
            }
            break;
        case 'X':
        case 'x':
            queue_command(usn, CMD_EXIT);
            break;
        case 'R':
        case 'r':
            queue_command(usn, CMD_ORBITMENU);
            break;
        case 'P':
        case 'p':
            if (planets[plr->orbit].type == HOMEBASE) {
                queue_command(usn, CMD_SHOP);
            } else {
                beep(usn);
            }
            break;
        case 'H':
        case 'h':
            if (planets[plr->orbit].type == HOMEBASE) {
                queue_command(usn, CMD_HIRE);
            } else {
                beep(usn);
            }
            break;
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
            if ((key == '6' || key == '7') && planets[plr->orbit].type != HOMEBASE) {
                beep(usn);
            } else {
                plr->orbkey = key;
                queue_command(usn, CMD_ASKBUY);
            }
            break;
        case 'E':
        case 'e':
            if (planets[plr->orbit].type == HOMEBASE) {
                plr->orbkey = key;
                queue_command(usn, CMD_ASKBUY);
            } else {
                beep(usn);
            }
            break;
        default:
            beep(usn);
        }
    }
    return(0);
}

int shop_key(usn, key)
int usn;
char key;
{
    struct player *plr;

    plr = &players[usn];
    plr->key = key;
    if (plr->inmode == IN_NUMBER && key != '\r') {
        number_key(usn);
    } else if (plr->inmode == IN_TARGET) {
        target_key(usn);
    } else {
        switch (key) {
        case '\r':
            break;
        case 'X':
        case 'x':
            queue_command(usn, CMD_EXIT);
            break;
        case 'R':
        case 'r':
            add_message("", usn);
            queue_command(usn, CMD_TRADE);
            break;
        case '+':
        case '8':
        case 'A':
            queue_command(usn, CMD_MODELUP);
            break;
        case '-':
        case '2':
        case 'B':
            queue_command(usn, CMD_MODELDOWN);
            break;
        case 'P':
        case 'p':
            queue_command(usn, CMD_BUYSHIP);
            break;
        default:
            beep(usn);
        }
    }
    return(0);
}

int hire_key(usn, key)
int usn;
char key;
{
    struct player *plr;

    plr = &players[usn];
    plr->key = key;
    if (plr->inmode == IN_TARGET) {
        target_key(usn);
        return(0);
    }
    switch (key) {
    case '\r':
        break;
    case 'X':
    case 'x':
        queue_command(usn, CMD_EXIT);
        break;
    case 'R':
    case 'r':
        queue_command(usn, CMD_TRADE);
        break;
    case '1':
    case '2':
    case '3':
    case '4':
        plr->orbkey = key;
        queue_command(usn, CMD_HIRECREW);
        break;
    default:
        beep(usn);
    }
    return(0);
}

void tell_sector(char *text, int usn)
{
    int i;

    for (i = 0; i < max_players; i++) {
        if (can_see(i, usn) && i != usn) {
            add_message(text, i);
        }
    }
}

void show_sector(int usn, int view, int except)
{
    int i;

    for (i = 0; i < max_players; i++) {
        if (can_see(i, usn) && i != except && players[i].view == view) {
            outprf(channels[i]);
        }
    }
    clrprf();
}

int weapons_out(int usn)
{
    int i;
    int count;
    struct player *plr;

    for (i = max_players + max_synthoids, count = 0, plr = &players[max_players + max_synthoids]; i < max_players + max_synthoids + num_weapons; i++, plr++) {
        if (can_see(i, i) && plr->owner == usn) {
            count++;
        }
    }
    return(count);
}

int decoys_out(int usn)
{
    int i;
    int count;
    struct player *plr;

    for (i = max_players + max_synthoids + 15, count = 0, plr = &players[max_players + max_synthoids + 15]; i < max_players + max_synthoids + num_decoys + MAXWPN; i++, plr++) {
        if (can_see(i, i) && plr->owner == usn) {
            count++;
        }
    }
    return(count);
}

void draw_sector(int usn)
{
    int i;
    int x;
    int y;
    int n;
    struct ship *other;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    for (i = 0, other = ships; i < max_players + num_synthoids; i++, other++) {
        if (can_see(i, usn) && !is_cloaked(i) && !is_weapon(i)) {
            x = atoi(spr("%2d", other->xpos / SQRWID + 1));
            y = atoi(spr("%2d", other->ypos / SQRHGT + 1));
            if (on_scanner(x, y)) {
                set_color(4, 0);
                put_at(y + 2, x + 24, i == usn ? "*" : spr("%c", i + 'A'));
                flush_text(usn);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        plr->bases[i] = -1;
        plr->hits[i] = 0;
    }
    for (i = 0, n = 0; i < num_planets; i++) {
        if (planets[i].secx == shp->secx && planets[i].secy == shp->secy) {
            x = atoi(spr("%2d", planets[i].xpos / SQRWID + 1));
            y = atoi(spr("%2d", planets[i].ypos / SQRHGT + 1));
            if (on_scanner(x, y)) {
                set_color(6, 0);
                put_at(y + 2, x + 24, spr("%c", n + 49));
                flush_text(usn);
            }
            plr->bases[n] = i;
            n++;
        }
    }
    prompt("", usn);
}

void number_key(int usn)
{
    struct player *plr;

    plr = &players[usn];
    switch (plr->key) {
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
        if (strlen(plr->input) < plr->maxlen) {
            plr->input[strlen(plr->input)] = plr->key;
            echo_key(usn, plr->key, 0);
        }
        break;
    case '\b':
    case 127:
        if (strlen(plr->input) > 0) {
            plr->input[strlen(plr->input) - 1] = 0;
            echo_key(usn, plr->key, -2);
        } else {
            beep(usn);
        }
        break;
    default:
        beep(usn);
    }
}

void text_key(int usn)
{
    struct player *plr;

    plr = &players[usn];
    switch (plr->key) {
    case '\b':
    case 127:
        if (strlen(plr->input) > 0) {
            plr->input[strlen(plr->input) - 1] = 0;
            echo_key(usn, plr->key, -2);
        } else {
            beep(usn);
        }
        break;
    default:
        if (plr->cmd == CMD_HAIL) {
            if (strlen(plr->input) < plr->maxlen && plr->key >= ' ' && plr->key <= 'z') {
                plr->input[strlen(plr->input)] = plr->key;
                echo_key(usn, plr->key, 0);
            }
        } else if ((plr->key >= 'A' || plr->key >= 'a') && (plr->key <= 'Z' || plr->key <= 'z')) {
            if (plr->key >= 'a' && plr->key <= 'z') {
                plr->key -= 'a' - 'A';
            }
            if (strlen(plr->input) < plr->maxlen) {
                plr->input[strlen(plr->input)] = plr->key;
                if (plr->cmd == CMD_SETPASSWD || plr->cmd == CMD_PASSWD2 || plr->cmd == CMD_ASKTRDPASSWD || plr->cmd == CMD_ASKPASS) {
                    echo_key(usn, 42, 0);
                } else {
                    echo_key(usn, plr->key, 0);
                }
            }
        }
    }
}

void target_key(int usn)
{
    int target;
    struct player *plr;

    plr = &players[usn];
    plr->inmode = IN_NONE;
    if (plr->key == '\r' && plr->cmd != CMD_ASKCLAIM) {
        sprintf(line, "No ship or planet selected, Sir!");
        add_message(line, usn);
        prompt("", usn);
    } else if (plr->cmd == CMD_ASKBANK) {
        prompt("", usn);
        queue_command(usn, CMD_BANK);
    } else if (plr->cmd == CMD_ASKCLAIM) {
        prompt("", usn);
        queue_command(usn, CMD_CLAIM);
    } else if (plr->key >= '1' && plr->key <= '4') {
        echo_key(usn, plr->key, 0);
        prompt("", usn);
        plr->orbit = base_at(usn, plr->key);
        if (plr->orbit == -1) {
            sprintf(line, "Planet %c does not exist in this sector, Sir!", plr->key);
            add_message(line, usn);
        } else {
            switch (plr->cmd) {
            case CMD_ASKORBIT:
                queue_command(usn, CMD_ORBIT);
                break;
            case CMD_ASKSCAN:
                queue_command(usn, CMD_SCANBASE);
                break;
            case CMD_ASKPASS:
                queue_command(usn, CMD_ASKPASS2);
                break;
            default:
                sprintf(line, "I don't understand, Sir!");
                add_message(line, usn);
            }
        }
    } else if ((plr->key >= 'A' || plr->key >= 'a') && (plr->key <= 'Z' || plr->key <= 'z')) {
        if (plr->key >= 'a' && plr->key <= 'z') {
            plr->key -= 'a' - 'A';
        }
        target = plr->key - 65;
        if (is_weapon(target) || ships[target].flags & SF_CLOAK || !can_see(target, usn)) {
            prompt("", usn);
            sprintf(line, "Sir, I can't locate ship %s!", spr("%c", target + 'A'));
            add_message(line, usn);
        } else {
            echo_key(usn, plr->key, 0);
            prompt("", usn);
            switch (plr->cmd) {
            case CMD_ASKSCAN:
                plr->scanreq = target;
                queue_command(usn, CMD_SCAN);
                break;
            case CMD_ASKLOCK:
                plr->lockreq = target;
                queue_command(usn, CMD_LOCK);
                break;
            case CMD_ASKMISSILE:
                plr->target = target;
                queue_command(usn, CMD_MISSILE);
                break;
            case CMD_ASKTORPEDO:
                plr->target = target;
                queue_command(usn, CMD_TORPEDO);
                beep(usn);
                break;
            default:
                beep(usn);
            }
        }
    }
}

void slow_tick()
{
    int range;
    int usn;
    int slot;
    int angle;
    int base;
    int charge;
    long dx;
    long dy;
    struct ship *shp;
    struct player *plr;
    struct bank *cap;
    int bearing;

    grow_timer += 5;
    if (grow_timer == 60) {
        grow_timer = 0;
        grow_planet();
    }
    for (usn = 0, shp = ships, plr = players, cap = banks; usn < max_players; usn++, shp++, plr++, cap++) {
        if (can_see(usn, usn)) {
            for (slot = 0; slot < 4; slot++) {
                if ((base = plr->bases[slot]) != -1) {
                    dx = planets[base].xpos - shp->xpos;
                    dy = shp->ypos - planets[base].ypos;
                    range = distance(dy, dx, 0);
                    if (range <= 1000 && planets[base].shields > 0 && players[usn].hits[slot] == 0 && shp->warp > 0 && !sameas(planets[base].owner, cap->userid) && planets[base].down == 0 && planets[base].type == STARBASE) {
                        stop_ship(usn);
                        hit_ship(usn, planets[base].shields >= 10 ? planets[base].shields / 10 * 2 : 2, usn);
                        if ((charge = planets[base].shields) > 2) {
                            planets[base].shields -= charge / 2;
                        }
                        if (planets[base].shields >= 15) {
                            sprintf(line, "You have just run into starbase %d's shields, Sir!", slot + 1);
                            add_message(line, usn);
                            shp->warp = -12;
                            move_ship(usn);
                            shp->warp = 0;
                        } else {
                            sprintf(line, "You have broken through the starbase shields, Sir! YAY!");
                            add_message(line, usn);
                            planets[base].shields = 0;
                        }
                        save_planet(base);
                        plr->flags |= PF_LASERED;
                    }
                }
            }
            if (plr->lock != -1 && !(plr->flags & PF_DOCKED) && (!(plr->flags & PF_ORBIT) || plr->flags & PF_TRADING)) {
                if (plr->view == 1 && !is_cloaked(plr->lockreq)) {
                    if (shp->flags & SF_RIGHT) {
                        if (plr->dspflg & DF_LOCKED) {
                            clear_window(usn, 0, 1);
                            scan_labels(usn, 0);
                            plr->dspflg &= ~DF_LOCKED;
                        }
                        scan_ship(usn, 0, plr->lock);
                    } else {
                        if (plr->dspflg & DF_LOCKED) {
                            clear_window(usn, 1, 1);
                            scan_labels(usn, 1);
                            plr->dspflg &= ~DF_LOCKED;
                        }
                        scan_ship(usn, 1, plr->lock);
                    }
                }
                dx = ships[plr->lockreq].xpos - shp->xpos;
                dy = shp->ypos - ships[plr->lockreq].ypos;
                angle = distance(dy, dx, 1);
                range = distance(dy, dx, 0);
                bearing = bearing_to(shp->heading, angle);
                if ((bearing > 170 && bearing < 190) || range > 5000) {
                    sprintf(line, "Sensors report lock lost on ship %s, Sir!", spr("%c", plr->lockreq + 'A'));
                    add_message(line, usn);
                    sprintf(line, "Ship %s has lost lock on our ship, Sir!", spr("%c", usn + 'A'));
                    add_message(line, plr->lockreq);
                    plr->lock = -1;
                }
            }
        }
    }
    for (usn = 0, shp = ships, plr = players; usn < max_players + num_synthoids; usn++, shp++, plr++) {
        if (can_see(usn, usn)) {
            if (usn < max_players) {
                show_energy(usn);
                destruct_tick(usn);
            }
            if (shp->heading != plr->newhead) {
                sprintf(line, "Ship turned to heading %d, Sir!", plr->newhead);
                add_message(line, usn);
                shp->heading = plr->newhead;
                show_heading(usn);
            }
            if (shp->flags & SF_SHIELDS && shp->shields < classes[shp->class].shields && !(shp->broken & BROKEN_SHIELDS)) {
                shp->shields++;
                if (shp->shields == classes[shp->class].shields) {
                    sprintf(line, "Shields are now charged to capacity, Sir!");
                    add_message(line, usn);
                }
                show_shields(usn, -1);
            }
            if (shp->broken != 0) {
                if (shp->broken & BROKEN_SHIELDS) {
                    plr->timers[0] += 5;
                }
                if (plr->timers[0] >= 320 - shp->class * 10) {
                    sprintf(line, "Shields have been repaired, Sir!");
                    add_message(line, usn);
                    shp->broken &= ~BROKEN_SHIELDS;
                    plr->timers[0] = 0;
                }
            }
            if (shp->damage > 0) {
                plr->timers[1] += 5;
                if (plr->timers[1] >= 160 - shp->class * 10) {
                    shp->damage--;
                    plr->timers[1] = 0;
                    show_damage(usn, usn);
                }
            }
            if (plr->flags & PF_LASERED) {
                dx = planets[plr->orbit].xpos - shp->xpos;
                dy = shp->ypos - planets[plr->orbit].ypos;
                range = distance(dy, dx, 0);
                if (planets[plr->orbit].lasers == 0 || range >= 2000) {
                    plr->flags &= ~PF_LASERED;
                } else {
                    sprintf(line, "You are being fired upon by lasers, Sir! Run!");
                    add_message(line, usn);
                    beep(usn);
                    hit_ship(usn, 1, usn);
                }
            }
            if (shp->phasers < classes[shp->class].phasers * 20) {
                shp->phasers += 10;
                if (shp->phasers == classes[shp->class].phasers * 20) {
                    sprintf(line, "Phasers are now charged to capacity, Sir!");
                    add_message(line, usn);
                }
                show_phasers(usn);
            }
        }
    }
    rtkick(5, slow_tick);
}

void lose_lock(int weapon, int target)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[weapon];
    plr = &players[weapon];
    if (shp->class == CLS_MISSILE || shp->class == CLS_TORPEDO) {
        if (target != -1) {
            sprintf(line, "System reports a %s has lost lock on you, Sir!", classes[shp->class].name);
            add_message(line, target);
        }
        sprintf(line, "A %s of ours has lost lock on ship %s, Sir!", classes[shp->class].name, spr("%c", target + 'A'));
        add_message(line, plr->owner);
        remove_weapon(weapon);
    }
}

void warp_tick()
{
    int usn;
    struct ship *shp;
    struct player *plr;

    for (usn = 0, shp = ships, plr = players; usn < max_players + max_synthoids + num_decoys + MAXWPN; usn++, shp++, plr++) {
        if (can_see(usn, usn) && shp->warp != plr->newwarp) {
            if (plr->accel == classes[shp->class].accel) {
                if (shp->warp > 0 && shp->flags & SF_SHIELDS) {
                    sprintf(line, "Shields are being lowered, Sir!");
                    add_message(line, usn);
                    switch_shields(usn);
                }
                if (shp->warp == 0 && !is_weapon(usn)) {
                    sprintf(line, "Ship %s has gone to warp, Sir!", spr("%c", usn + 'A'));
                    tell_sector(line, usn);
                }
                if (shp->warp > plr->newwarp) {
                    use_energy(usn, 5, 0);
                    shp->warp--;
                    if (shp->warp == plr->newwarp) {
                        if (shp->warp == 0) {
                            if (!is_weapon(usn)) {
                                sprintf(line, "Ship %s has come out of warp, Sir!", spr("%c", usn + 'A'));
                                tell_sector(line, usn);
                            }
                            sprintf(line, "Now at a complete stop, Sir.");
                            add_message(line, usn);
                            show_warp(usn);
                        } else {
                            sprintf(line, "Desired warp speed %d reached, Sir.", shp->warp);
                            add_message(line, usn);
                            show_warp(usn);
                        }
                    } else {
                        show_warp(usn);
                    }
                } else {
                    shp->warp++;
                    use_energy(usn, 8, 0);
                    if (shp->warp == plr->newwarp) {
                        if (shp->warp == classes[shp->class].warp) {
                            sprintf(line, "Maximum warp speed %d now attained, Sir.", shp->warp);
                            add_message(line, usn);
                            show_warp(usn);
                        } else {
                            sprintf(line, "Desired warp speed %d reached, Sir.", shp->warp);
                            add_message(line, usn);
                            show_warp(usn);
                        }
                    } else {
                        show_warp(usn);
                    }
                }
                plr->accel = 0;
            } else {
                plr->accel++;
            }
        }
    }
    for (usn = 0, shp = ships, plr = players; usn < max_players; usn++, shp++, plr++) {
        if (can_see(usn, usn)) {
            if (shp->flags & SF_CLOAK) {
                use_energy(usn, 30, 0);
            }
            if (shp->flags & SF_SHIELDS) {
                use_energy(usn, 25, 0);
            }
            if (queues[usn].next < queues[usn].count) {
                if (mail_sent != 0) {
                    set_color(3, 0);
                    sprintf(line, "COMM> %s\x1b[K", queues[usn].msg[queues[usn].next]);
                    put_at(23, 0, line);
                    mail_sent = 0;
                } else {
                    set_color(7, 0);
                    sprintf(line, "%s\x1b[K", queues[usn].msg[queues[usn].next]);
                    put_at(24, 0, line);
                }
                home_cursor(usn);
                queues[usn].next++;
                if (queues[usn].next == queues[usn].count) {
                    players[usn].lastmsg = queues[usn].count;
                    queues[usn].next = queues[usn].count = 0;
                }
            }
        }
    }
    rtkick(1, warp_tick);
}

void move_ships()
{
    int usn;
    struct ship *shp;

    for (usn = 0, shp = ships; usn < max_players + num_synthoids; usn++, shp++) {
        if (can_see(usn, usn)) {
            move_ship(usn);
            use_energy(usn, shp->warp << 3, 0);
        }
    }
    rtkick(1, move_ships);
}

void move_weapons()
{
    int i;

    for (i = max_players + max_synthoids; i < max_players + max_synthoids + num_decoys + MAXWPN; i++) {
        if (can_see(i, i)) {
            move_ship(i);
        }
    }
    call_waiting();
    if (queue_length() && num_players < max_players) {
        for (i = 0; i < max_players - num_players; i++) {
            if (wait_queue[i] != -1) {
                if (wait_ticks[i] == -1) {
                    page_waiting(i);
                    wait_ticks[i] = 0;
                } else if (wait_ticks[i] == 30) {
                    wait_queue[i] = -1;
                    wait_ticks[i] = -1;
                    close_ranks();
                } else {
                    wait_ticks[i]++;
                }
            }
        }
    }
    rtkick(2, move_weapons);
}

void move_ship(int usn)
{
    int oldx;
    int oldy;
    struct ship *shp;

    shp = &ships[usn];
    if (shp->heading >= 0 && shp->heading <= 90) {
        shp->ypos -= (90 - shp->heading) * shp->warp;
        shp->xpos += shp->heading * shp->warp;
    } else if (shp->heading >= 90 && shp->heading <= 180) {
        shp->ypos += (shp->heading - 90) * shp->warp;
        shp->xpos += (180 - shp->heading) * shp->warp;
    } else if (shp->heading >= 180 && shp->heading <= 270) {
        shp->ypos += (270 - shp->heading) * shp->warp;
        shp->xpos -= (shp->heading - 180) * shp->warp;
    } else if (shp->heading >= 270 && shp->heading <= 360) {
        shp->xpos -= (360 - shp->heading) * shp->warp;
        shp->ypos -= (shp->heading - 270) * shp->warp;
    }
    oldx = shp->secx;
    oldy = shp->secy;
    if (shp->ypos > 10000) {
        erase_sector(usn);
        if (shp->secy + 1 > 12) {
            shp->secy = 1;
        } else {
            shp->secy++;
        }
        shp->ypos = 0;
        change_sector(oldx, oldy, shp->secx, shp->secy, usn);
    } else if (shp->ypos < 0) {
        erase_sector(usn);
        if (shp->secy - 1 < 1) {
            shp->secy = 12;
        } else {
            shp->secy--;
        }
        shp->ypos = 10000;
        change_sector(oldx, oldy, shp->secx, shp->secy, usn);
    } else if (shp->xpos < 0) {
        erase_sector(usn);
        if (shp->secx - 1 < 1) {
            shp->secx = 38;
        } else {
            shp->secx--;
        }
        shp->xpos = 10000;
        change_sector(oldx, oldy, shp->secx, shp->secy, usn);
    } else if (shp->xpos > 10000) {
        erase_sector(usn);
        if (shp->secx + 1 > 38) {
            shp->secx = 1;
        } else {
            shp->secx++;
        }
        shp->xpos = 0;
        change_sector(oldx, oldy, shp->secx, shp->secy, usn);
    }
    plot_ship(usn);
}

void change_sector(int oldx, int oldy, int newx, int newy, int usn)
{
    int i;
    int oldtaken;
    int newtaken;
    struct player *other;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (shp->class == CLS_MISSILE || shp->class == CLS_TORPEDO) {
        sprintf(line, "Sir, a %s has gone off target and has been destroyed!", classes[shp->class].name);
        add_message(line, plr->owner);
        remove_weapon(usn);
    } else if (shp->class == CLS_DECOY) {
        sprintf(line, "A decoy of ours has lost lock on its target, Sir!");
        add_message(line, plr->owner);
        remove_decoy(usn);
    } else {
        show_position(usn);
        for (i = max_players + max_synthoids, other = &players[max_players + max_synthoids]; i < max_players + max_synthoids + num_weapons; i++, other++) {
            if (can_see(i, i) && other->owner == usn) {
                remove_weapon(i);
            }
        }
        oldtaken = sector_taken(usn, oldx, oldy);
        newtaken = sector_taken(usn, newx, newy);
        if (plr->view == 0) {
            if (oldtaken == 0 && in_galaxy(oldx, oldy)) {
                set_color(2, 0);
                put_at(oldy + 2, oldx + oldx + 1, "Ü");
                flush_text(usn);
            }
            if (newtaken == 0 && in_galaxy(newx, newy)) {
                set_color(4, 0);
                put_at(newy + 2, newx + newx + 1, "Ü");
                flush_text(usn);
            }
        }
        if (!is_cloaked(usn)) {
            if (oldtaken == 0 && in_galaxy(oldx, oldy)) {
                set_color(2, 0);
                put_at(oldy + 2, oldx + oldx + 1, "Ü");
                show_sector(-1, 0, usn);
            }
            if (newtaken == 0 && in_galaxy(newx, newy)) {
                set_color(1, 0);
                put_at(newy + 2, newx + newx + 1, "Ü");
                show_sector(-1, 0, usn);
            }
        }
        show_arrivals(usn);
        home_cursors(-1, 0);
    }
}

void cloak_sector(int oldx, int oldy, int newx, int newy, int usn)
{
    int oldtaken;
    int newtaken;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    oldtaken = sector_taken(usn, oldx, oldy);
    newtaken = sector_taken(usn, newx, newy);
    if (plr->view == 0) {
        if (oldtaken == 0 && in_galaxy(oldx, oldy)) {
            set_color(2, 0);
            put_at(oldy + 2, oldx + oldx + 1, "Ü");
            flush_text(usn);
        }
        if (newtaken == 0 && in_galaxy(newx, newy)) {
            set_color(4, 0);
            put_at(newy + 2, newx + newx + 1, "Ü");
            flush_text(usn);
        }
    }
    if (oldtaken == 0 && in_galaxy(oldx, oldy)) {
        set_color(2, 0);
        put_at(oldy + 2, oldx + oldx + 1, "Ü");
        show_sector(-1, 0, usn);
    }
    if (!(shp->flags & SF_CLKCHG) && newtaken == 0 && in_galaxy(newx, newy)) {
        set_color(1, 0);
        put_at(newy + 2, newx + newx + 1, "Ü");
        show_sector(-1, 0, usn);
    }
    home_cursors(-1, 0);
}

void erase_sector(int usn)
{
    int i;
    int base;
    int x;
    int y;
    struct ship *other;
    struct player *plr;

    plr = &players[usn];
    if (on_scanner(plr->scanx, plr->scany)) {
        set_color(0, 0);
        put_at(plr->scany + 2, plr->scanx + 24, " ");
        show_sector(usn, 1, usn);
        home_cursors(usn, 1);
    }
    if (!is_weapon(usn) && plr->view == 1) {
        for (i = 0, other = ships; i < max_players + num_synthoids; i++, other++) {
            if (can_see(i, usn) && i != usn) {
                x = atoi(spr("%2d", other->xpos / SQRWID + 1));
                y = atoi(spr("%2d", other->ypos / SQRHGT + 1));
                if (on_scanner(x, y)) {
                    set_color(0, 0);
                    put_at(y + 2, x + 24, " ");
                    flush_text(usn);
                }
            }
        }
        for (i = 0; i < 4; i++) {
            base = plr->bases[i];
            if (base != -1) {
                x = atoi(spr("%2d", planets[base].xpos / SQRWID + 1));
                y = atoi(spr("%2d", planets[base].ypos / SQRHGT + 1));
                if (on_scanner(x, y)) {
                    set_color(0, 0);
                    put_at(y + 2, x + 24, " ");
                    flush_text(usn);
                }
            }
        }
    }
}

void show_arrivals(int usn)
{
    int i;
    int n;
    int x;
    int y;
    struct ship *other;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (!is_weapon(usn) && plr->view == 1) {
        for (i = 0, other = ships; i < max_players + num_synthoids; i++, other++) {
            if (can_see(i, usn) && i != usn) {
                x = atoi(spr("%2d", other->xpos / SQRWID + 1));
                y = atoi(spr("%2d", other->ypos / SQRHGT + 1));
                if (on_scanner(x, y)) {
                    set_color(3, 0);
                    put_at(y + 2, x + 24, spr("%c", i + 'A'));
                    flush_text(usn);
                }
            }
        }
        for (i = 0; i < 4; i++) {
            plr->bases[i] = -1;
            plr->hits[i] = 0;
        }
        for (i = 0, n = 0; i < num_planets; i++) {
            if (planets[i].secx == shp->secx && planets[i].secy == shp->secy) {
                x = atoi(spr("%2d", planets[i].xpos / SQRWID + 1));
                y = atoi(spr("%2d", planets[i].ypos / SQRHGT + 1));
                if (on_scanner(x, y)) {
                    set_color(6, 0);
                    put_at(y + 2, x + 24, spr("%c", n + 49));
                    flush_text(usn);
                }
                plr->bases[n] = i;
                n++;
            }
        }
    }
}

void plot_ship(int usn)
{
    int x;
    int taken;
    int oldtaken;
    int y;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (!is_weapon(usn)) {
        x = atoi(spr("%2d", shp->xpos / SQRWID + 1));
        y = atoi(spr("%2d", shp->ypos / SQRHGT + 1));
        if (y < 1) {
            y = 1;
        }
        if (y > 12) {
            y = 12;
        }
        if (x < 1) {
            x = 1;
        }
        if (x > 31) {
            x = 31;
        }
        if (x != plr->scanx || plr->scany != y || shp->flags & SF_CLKCHG) {
            shp->flags &= ~SF_CLKCHG;
            taken = square_taken(usn, x, y);
            oldtaken = square_taken(usn, plr->scanx, plr->scany);
            if (plr->view == 1) {
                if (oldtaken == 0 && on_scanner(plr->scanx, plr->scany)) {
                    set_color(0, 0);
                    put_at(plr->scany + 2, plr->scanx + 24, " ");
                    flush_text(usn);
                    home_cursor(usn);
                }
                if (taken == 0 && on_scanner(x, y)) {
                    set_color(4, 0);
                    put_at(y + 2, x + 24, "*");
                    flush_text(usn);
                    home_cursor(usn);
                }
            }
            if (oldtaken == 0 && on_scanner(plr->scanx, plr->scany)) {
                set_color(0, 0);
                put_at(plr->scany + 2, plr->scanx + 24, " ");
                show_sector(usn, 1, usn);
            }
            if (!is_hidden(usn) && taken == 0 && on_scanner(x, y)) {
                set_color(3, 0);
                put_at(y + 2, x + 24, spr("%c", usn + 'A'));
                show_sector(usn, 1, usn);
            }
            home_cursors(usn, 1);
            plr->scanx = x;
            plr->scany = y;
        }
    }
}

int square_taken(int usn, int x, int y)
{
    int i;
    int n;
    int shpx;
    int shpy;
    struct ship *shp;
    struct player *plr;

    plr = &players[usn];
    for (i = 0, shp = ships; i < max_players + num_synthoids; i++, shp++) {
        if (can_see(i, usn) && i != usn) {
            shpx = atoi(spr("%2d", shp->xpos / SQRWID + 1));
            shpy = atoi(spr("%2d", shp->ypos / SQRHGT + 1));
            if (shpx == x && shpy == y) {
                plr->overlap = i;
                return(1);
            }
        }
    }
    if (!can_see(usn, -1)) {
        return(0);
    }
    for (i = 0; i < 4; i++) {
        if ((n = plr->bases[i]) != -1) {
            shpx = atoi(spr("%2d", planets[n].xpos / SQRWID + 1));
            shpy = atoi(spr("%2d", planets[n].ypos / SQRHGT + 1));
            if (shpx == x && shpy == y) {
                plr->overlap = -1;
                return(1);
            }
        }
    }
    return(0);
}

int sector_taken(int usn, int x, int y)
{
    int i;
    struct ship *shp;

    for (i = 0, shp = ships; i < max_players + num_synthoids; i++, shp++) {
        if (can_see(i, i) && i != usn && shp->secx == x && shp->secy == y) {
            return(1);
        }
    }
    return(0);
}

void home_cursors(int usn, int view)
{
    int i;

    for (i = 0; i < max_players; i++) {
        if (can_see(i, usn) && i != usn && players[i].view == view) {
            set_color(7, 0);
            if (players[i].inmode == IN_NONE) {
                prf("\x1b[%d;%dH", 16, 2);
            } else {
                prf("\x1b[%d;%dH", 16, (players[i].inmode == IN_NUMBER || players[i].inmode == IN_TEXT ? strlen(players[i].input) : 0) + strlen(queues[i].prompt) + 2);
            }
            outprf(channels[i]);
        }
    }
    clrprf();
}

void home_cursor(int usn)
{
    struct player *plr;

    if (channels[usn] != -1) {
        plr = &players[usn];
        if (can_see(usn, usn) && usn < max_players) {
            set_color(7, 0);
            if (plr->inmode == IN_NONE) {
                prf("\x1b[%d;%dH", 16, 2);
            } else {
                prf("\x1b[%d;%dH", 16, (plr->inmode == IN_NUMBER || plr->inmode == IN_TEXT ? strlen(plr->input) : 0) + strlen(queues[usn].prompt) + 2);
            }
            flush_text(usn);
        }
    }
}

void echo_key(int usn, char key, int back)
{
    struct player *plr;

    plr = &players[usn];
    prf("\x1b[0;1;37;40m");
    prf(spr("\x1b[%d;%dH%c", 16,
        (plr->inmode == IN_NUMBER || plr->inmode == IN_TEXT ? strlen(plr->input) - back : 1) + strlen(queues[usn].prompt) + 1, key));
    flush_text(usn);
}

void hit_ship(int attacker, int points, int usn)
{
    struct ship *shp;
    int charge;

    if (attacker >= 0 && usn >= 0 && points >= 0) {
        shp = &ships[attacker];
        if (!(shp->flags & SF_SHIELDS) && !(shp->broken & BROKEN_SHIELDS)) {
            switch_shields(attacker);
        }
        if (ships[usn].class == CLS_ROAMER) {
            ships[usn].flags |= SF_ANGRY;
        }
        if (!(ships[usn].flags & SF_SHIELDS)) {
            ships[usn].damage += points;
            show_damage(usn, usn);
            check_ship(attacker, usn);
        } else {
            if ((charge = ships[usn].shields) >= points) {
                ships[usn].shields -= points;
                show_shields(usn, -1);
            } else if (charge < points) {
                ships[usn].damage += points - ships[usn].shields;
                show_damage(usn, usn);
                show_shields(usn, 0);
                ships[usn].broken |= BROKEN_SHIELDS;
                ships[usn].flags &= ~SF_SHIELDS;
                ships[usn].shields = 0;
                check_ship(attacker, usn);
            }
        }
    }
}

void check_ship(int attacker, int usn)
{
    int i;
    int x;
    int y;
    int taken;
    int count;

    if (ships[usn].damage > 15) {
        x = ships[usn].secx;
        y = ships[usn].secy;
        destroy_ship(attacker, usn);
        if (usn < max_players) {
            setbtv(ship_file);
            if (obtbtv(&tmp_ship, ships[usn].key, 0, 5)) {
                delbtv();
                setbtv(cargo_file);
                if (obtbtv(&tmp_cargo, cargoes[usn].key, 0, 5)) {
                    delbtv();
                    show_text(DEAD, usn);
                    btutrg(channels[usn], 0);
                    user[channels[usn]].substt = ST_RETURN;
                    taken = sector_taken(usn, players[usn].scanx, players[usn].scany);
                    if (taken == 0 && in_galaxy(x, y)) {
                        set_color(2, 0);
                        put_at(y + 2, x + x + 1, "Ü");
                        show_sector(-1, 0, usn);
                        home_cursors(-1, 0);
                    }
                    banks[usn].ships[players[usn].shipno] = -1;
                    for (i = 0, count = 0; i < NSHIPS; i++) {
                        if (banks[usn].ships[i] != -1) {
                            count++;
                        }
                    }
                    if (count > 0) {
                        setbtv(bank_file);
                        if (obtbtv(&tmp_bank, banks[usn].userid, 0, 5)) {
                            updbtv(&banks[usn]);
                        } else {
                            catastro("NovaTrek: User record missing during update, Sir!");
                            return;
                        }
                    } else {
                        setbtv(bank_file);
                        if (obtbtv(&tmp_bank, banks[usn].userid, 0, 5)) {
                            delbtv();
                        } else {
                            catastro("NovaTrek: User record missing during deletion, Sir!");
                            return;
                        }
                    }
                    setmem(&ships[usn], sizeof(struct ship), 0);
                    setmem(&cargoes[usn], sizeof(struct cargo), 0);
                    setmem(&banks[usn], sizeof(struct bank), 0);
                    setmem(&players[usn], sizeof(struct player), 0);
                }
            }
        } else {
            setmem(&ships[usn], sizeof(struct ship), 0);
            setmem(&players[usn], sizeof(struct player), 0);
            setmem(&cargoes[usn], sizeof(struct cargo), 0);
            setmem(&banks[usn], sizeof(struct bank), 0);
            new_synthoid(usn);
            change_sector(x, y, ships[usn].secx, ships[usn].secy, usn);
        }
    }
}

void orbit_menu(int usn)
{
    int row;
    int col;
    struct player *plr;

    row = 5;
    col = 3;
    plr = &players[usn];
    set_color(6, 0);
    put_at(row, col, spr("<\x1b[37mD\x1b[36m> Dock at %s", planets[plr->orbit].type == PLANET ? "Planet" : "Starbase"));
    row++;
    if (planets[plr->orbit].type == STARBASE || planets[plr->orbit].type == HOMEBASE) {
        put_at(row, col, "<\x1b[37mT\x1b[36m> Trade with Base");
        row++;
    }
    if (planets[plr->orbit].type != HOMEBASE && !sameas(planets[plr->orbit].owner, "Nobodyown") && !sameas(planets[plr->orbit].owner, banks[usn].userid)) {
        put_at(row, col, spr("<\x1b[37mA\x1b[36m> Attack %s", planets[plr->orbit].type == PLANET ? "Planet" : "Starbase"));
        row++;
    }
    put_at(row, col, "<\x1b[37mR\x1b[36m> Return to ship");
    flush_text(usn);
    prompt("", usn);
}

void dock_menu(int usn)
{
    int col;
    int row;

    col = 3;
    set_color(6, 0);
    put_at(3, col, "<\x1b[37mP\x1b[36m> Password change");
    put_at(4, col, "<\x1b[37mA\x1b[36m> Adjust taxes");
    flush_text(usn);
    put_at(5, col, "<\x1b[37mB\x1b[36m> Planetary Bank");
    put_at(6, col, "<\x1b[37mN\x1b[36m> Rename planet");
    if (planets[players[usn].orbit].type == STARBASE) {
        put_at(7, col, "<\x1b[37mS\x1b[36m> Toggle shields");
        row = 8;
    } else {
        row = 7;
    }
    put_at(row, col, "\x1b[36m<\x1b[37mR\x1b[36m> Return to orbit");
    row += 2;
    flush_text(usn);
    put_at(row, col, spr("\x1b[36m<\x1b[37mF\x1b[36m> Remove bomb \x1b[37m%d", planets[players[usn].orbit].bombs));
    row++;
    put_at(row, col, spr("\x1b[36m<\x1b[37mG\x1b[36m> Remove PDMs \x1b[37m%d", planets[players[usn].orbit].pdms));
    row++;
    put_at(row, col, "\x1b[36m<\x1b[37mH\x1b[36m> Add bombs");
    row++;
    put_at(row, col, "\x1b[36m<\x1b[37mI\x1b[36m> Add PDM's");
    flush_text(usn);
    col = 59;
    put_at(3, 59, "\x1b[36m<\x1b[37m1\x1b[36m> Remove workers");
    put_at(4, col, "\x1b[36m<\x1b[37m2\x1b[36m> Remove missiles");
    put_at(5, col, "\x1b[36m<\x1b[37m3\x1b[36m> Remove torpedoes");
    flush_text(usn);
    put_at(6, col, "\x1b[36m<\x1b[37m4\x1b[36m> Remove decoys");
    put_at(7, col, "\x1b[36m<\x1b[37m5\x1b[36m> Remove pods");
    put_at(8, col, "\x1b[36m<\x1b[37m6\x1b[36m> Remove lasers");
    flush_text(usn);
    put_at(9, col, "\x1b[36m<\x1b[37m7\x1b[36m> Add workers");
    put_at(10, col, "\x1b[36m<\x1b[37m8\x1b[36m> Add missiles");
    flush_text(usn);
    put_at(11, col, "\x1b[36m<\x1b[37m9\x1b[36m> Add torpedoes");
    put_at(12, col, "\x1b[36m<\x1b[37m0\x1b[36m> Add decoys");
    put_at(13, col, "\x1b[36m<\x1b[37mD\x1b[36m> Add pods");
    put_at(14, col, "\x1b[36m<\x1b[37mE\x1b[36m> Add lasers");
    flush_text(usn);
    prompt("", usn);
}

void help_screen(int usn)
{
    int col;

    col = 3;
    set_color(6, 0);
    put_at(3, col, "<\x1b[37mW\x1b[36m> Use warp drives");
    put_at(4, col, "<\x1b[37m1\x1b[36m> Set warp heading");
    flush_text(usn);
    put_at(5, col, "<\x1b[37mZ\x1b[36m> Long/short scan");
    put_at(6, col, "<\x1b[37m9\x1b[36m> Scan ship/planet");
    flush_text(usn);
    put_at(7, col, "<\x1b[37mL\x1b[36m> Lock on a ship");
    put_at(8, col, "<\x1b[37m2\x1b[36m> Set phaser focus");
    put_at(9, col, "<\x1b[37mP\x1b[36m> Fire phasers");
    flush_text(usn);
    put_at(10, col, "<\x1b[37mS\x1b[36m> Shields up/down");
    put_at(11, col, "<\x1b[37mC\x1b[36m> Cloaking on/off");
    put_at(12, col, "<\x1b[37m.\x1b[36m> Rotate +2 deg");
    flush_text(usn);
    put_at(13, col, "<\x1b[37m,\x1b[36m> Rotate -2 deg");
    put_at(14, col, "<\x1b[37mT\x1b[36m> Fire torpedo");
    flush_text(usn);
    col = 59;
    put_at(3, 59, "<\x1b[37mM\x1b[36m> Fire missile");
    put_at(4, col, "<\x1b[37mD\x1b[36m> Launch decoy");
    put_at(5, col, "<\x1b[37mO\x1b[36m> Orbit a planet");
    put_at(6, col, "<\x1b[37mH\x1b[36m> Send hail");
    flush_text(usn);
    put_at(7, col, "<\x1b[37m!\x1b[36m> Self-destruct");
    put_at(8, col, "<\x1b[37mU\x1b[36m> Player listing");
    put_at(9, col, "<\x1b[37m%\x1b[36m> Total destruct");
    put_at(10, col, "<\x1b[37mB\x1b[36m> Request Pass");
    put_at(11, col, "<\x1b[37mR\x1b[36m> Redisplay scan");
    put_at(12, col, "<\x1b[37m?\x1b[36m> This screen");
    put_at(13, col, "<\x1b[37mX\x1b[36m> Exit NovaTrek");
    flush_text(usn);
    players[usn].dspflg |= DF_LOCKED;
    ships[usn].flags |= SF_RELOCK;
    prompt("", usn);
}

void trade_menu(int usn)
{
    int col;
    int row;
    struct player *plr;

    col = 3;
    plr = &players[usn];
    set_color(6, 0);
    put_at(3, col, "<\x1b[37m1\x1b[36m> Buy Missiles");
    put_at(4, col, "<\x1b[37m2\x1b[36m> Buy Torpedoes");
    flush_text(usn);
    put_at(5, col, "<\x1b[37m3\x1b[36m> Buy Decoys");
    put_at(6, col, "<\x1b[37m4\x1b[36m> Buy Lasers");
    put_at(7, col, "<\x1b[37m5\x1b[36m> Buy Energy Pods");
    if (planets[plr->orbit].type == HOMEBASE) {
        put_at(8, col, "<\x1b[37m6\x1b[36m> Buy Bombs");
        put_at(9, col, "<\x1b[37m7\x1b[36m> Buy PDM's");
        row = 10;
    } else {
        row = 8;
    }
    flush_text(usn);
    if (planets[plr->orbit].type != HOMEBASE) {
        put_at(row, col, "<\x1b[37mR\x1b[36m> Return to orbit");
        flush_text(usn);
    }
    col = 59;
    if (planets[plr->orbit].type == HOMEBASE) {
        put_at(3, 59, "<\x1b[37mE\x1b[36m> Enlist Workers");
        put_at(4, col, "<\x1b[37mP\x1b[36m> Purchase Ship");
        flush_text(usn);
        put_at(5, col, "<\x1b[37mH\x1b[36m> Hire crew member");
        put_at(6, col, "<\x1b[37mR\x1b[36m> Return to orbit");
        flush_text(usn);
    }
    prompt("", usn);
}

void shop_menu(int usn)
{
    int i;
    struct player *plr;

    plr = &players[usn];
    set_color(7, 4);
    put_at(3, 3, "  +  Up    -  Down  ");
    set_color(6, 0);
    for (i = 0; i < 9; i++) {
        put_at(i + 5, 9, classes[i].name);
        flush_text(usn);
    }
    setmem(line, sizeof(line), 0);
    set_color(7, 0);
    sprintf(line, "Use + or - key to select ship, 'P' to purchase, or 'R' to exit.");
    add_message(line, usn);
    plr->model = 0;
    show_model(usn);
}

void list_players(int usn)
{
    int i;
    int row;

    set_color(6, 4);
    put_at(3, 3, "User-ID         Ship");
    set_color(7, 0);
    put_at(4, 3, "--------------- ----");
    set_color(6, 0);
    for (i = 0, row = 0; i < nterms; i++) {
        if (user[i].class != ONLINE && user[i].class != VACANT && user[i].class != SUPIPG && our_state() == user[i].state && user[i].substt == ST_PLAY) {
            sprintf(line, "\x1b[0;1;36m%-18.18s ", uacoff(i));
            strcat(line, spr("\x1b[37m%c\x1b[0m", find_player(i) + 'A'));
            put_at(row + 5, 3, line);
            flush_text(usn);
            row++;
        }
    }
    prompt("", usn);
    clrprf();
}

void hire_menu(int usn)
{
    int col;

    col = 3;
    set_color(6, 0);
    put_at(3, col, "<\x1b[37m1\x1b[36m> Hire Doctor");
    put_at(4, col, "<\x1b[37m2\x1b[36m> Hire General");
    flush_text(usn);
    put_at(5, col, "<\x1b[37m3\x1b[36m> Hire Nav");
    put_at(6, col, "<\x1b[37m4\x1b[36m> Hire Comm");
    put_at(7, col, "<\x1b[37mR\x1b[36m> Trading Menu");
    flush_text(usn);
    col = 59;
    set_color(5, 0);
    put_at(3, col, spr("%-5d Dolcar", doctor_price));
    put_at(4, col, spr("%-5d Dolcar", general_price));
    flush_text(usn);
    put_at(5, col, spr("%-5d Dolcar", nav_price));
    put_at(6, col, spr("%-5d Dolcar", comm_price));
    prompt("", usn);
}

void show_model(int usn)
{
    int class;
    struct player *plr;

    plr = &players[usn];
    class = plr->model;
    set_color(7, 0);
    put_at(5, 6, "-> ");
    set_color(6, 0);
    put_at(3, 59, spr("Price: %ld Dolcar", classes[class].price));
    put_at(4, 59, spr("Max Shield Lvl: %d", classes[class].shields));
    put_at(5, 59, spr("Max Phaser Lvl: %d", classes[class].phasers));
    flush_text(usn);
    put_at(6, 59, spr("      Cloaking: %s", classes[class].cloak == 0 ? "NO" : "YES"));
    put_at(7, 59, spr("    Damage Lvl: %d", classes[class].damage));
    put_at(8, 59, spr("      Max Warp: %d", classes[class].warp));
    flush_text(usn);
    put_at(9, 59, spr("    Excel. Lvl: %d", classes[class].accel));
    put_at(10, 59, spr("  Max Missiles: %d", classes[class].missiles));
    put_at(11, 59, spr(" Max Torpedoes: %d", classes[class].torps));
    flush_text(usn);
    put_at(12, 59, spr("    Max Decoys: %d", classes[class].decoys));
    put_at(13, 59, spr("     Max Bombs: %d", classes[class].bombs));
    put_at(14, 59, spr("   Max Workers: %d", classes[class].workers));
    flush_text(usn);
}

void update_model(int usn)
{
    int class;
    struct player *plr;

    plr = &players[usn];
    class = plr->model;
    set_color(7, 0);
    put_at(class + 5, 6, "-> ");
    set_color(6, 0);
    put_at(3, 66, spr("%-7ld Dolcar", classes[class].price));
    put_at(4, 75, spr("%-5d", classes[class].shields));
    put_at(5, 75, spr("%-5d", classes[class].phasers));
    flush_text(usn);
    put_at(6, 75, spr("%-3s", classes[class].cloak == 0 ? "NO" : "YES"));
    put_at(7, 75, spr("%-5d", classes[class].damage));
    put_at(8, 75, spr("%-5d", classes[class].warp));
    flush_text(usn);
    put_at(9, 75, spr("%-5d", classes[class].accel));
    put_at(10, 75, spr("%-5d", classes[class].missiles));
    put_at(11, 75, spr("%-5d", classes[class].torps));
    flush_text(usn);
    put_at(12, 75, spr("%-5d", classes[class].decoys));
    put_at(13, 75, spr("%-5d", classes[class].bombs));
    put_at(14, 75, spr("%-5d", classes[class].workers));
    flush_text(usn);
}

void show_panel(int usn)
{
    int col;
    struct ship *shp;
    struct cargo *crg;
    struct bank *cap;
    struct player *plr;

    plr = &players[usn];
    shp = &ships[usn];
    crg = &cargoes[usn];
    cap = &banks[usn];
    if (plr->panel == 1) {
        col = 14;
        set_color(6, 0);
        if (shp->flags & SF_SHIELDS) {
            put_at(19, col, spr("%-2d%s", shp->shields * 10, "%"));
        } else {
            put_at(19, col, spr("0 %s", "%"));
        }
        if (classes[shp->class].phasers > 0) {
            put_at(20, col, spr("%-3d%s", shp->phasers, "%"));
        } else {
            put_at(20, col, spr("NONE", shp->phasers, "%"));
        }
        put_at(21, col, spr("%-3s", shp->flags & SF_CLOAK ? "ON" : "OFF"));
        flush_text(usn);
        name_damage(usn, usn);
        put_at(22, col, spr("%-8s", plr->dmgtxt));
        col = 33;
        put_at(19, col, spr("%-2d", shp->warp));
        col = 30;
        put_at(20, col, spr("%-5d", shp->energy));
        put_at(21, col, spr("%-3d", shp->heading));
        put_at(22, col, spr("%-2d,%-2d", shp->secx, shp->secy));
        flush_text(usn);
        col = 14;
        put_at(18, col, spr("%s", classes[shp->class].name));
        col = 50;
        put_at(18, col, spr("%ld", cap->dolcar));
        put_at(19, col, spr("%d", shp->torps));
        flush_text(usn);
        put_at(20, col, spr("%d", shp->missiles));
        put_at(21, col, spr("%d", shp->decoys));
        put_at(22, col, spr("%ld", crg->workers));
        flush_text(usn);
        col = 64;
        put_at(19, col, spr("%d", crg->lasers));
        put_at(20, col, spr("%d", shp->pods));
        put_at(21, col, spr("%d", crg->bombs));
        put_at(22, col, spr("%d", crg->pdms));
        flush_text(usn);
        set_color(5, 0);
        if (shp->crew & CREW_DOCTOR) {
            put_at(18, 71, ">");
            flush_text(usn);
        }
        if (shp->crew & CREW_GENERAL) {
            put_at(19, 71, ">");
            flush_text(usn);
        }
        if (shp->crew & CREW_CAPTAIN) {
            put_at(20, 71, ">");
            flush_text(usn);
        }
        if (shp->crew & CREW_NAV) {
            put_at(21, 71, ">");
            flush_text(usn);
        }
        if (shp->crew & CREW_COMM) {
            put_at(22, 71, ">");
            flush_text(usn);
        }
    }
}

void show_base(int usn, int range, int angle, int bearing)
{
    int col;
    struct player *plr;

    col = 3;
    plr = &players[usn];
    set_color(2, 0);
    put_at(3, col, spr("Name: %s", planets[plr->orbit].name));
    put_at(4, col, spr("Class: %s", planets[plr->orbit].type == PLANET ? "Planet" : "Starbase"));
    put_at(5, col, spr("Owner: %s", sameas(planets[plr->orbit].owner, "Nobodyown") ? "Unclaimed" : planets[plr->orbit].owner));
    flush_text(usn);
    put_at(6, col, spr("Distance: %d", range));
    put_at(7, col, spr("   Angle: %d", angle));
    put_at(8, col, spr(" Bearing: %d", bearing));
    if (planets[plr->orbit].type == STARBASE) {
        put_at(9, col, spr(" Shields: %-3d%c", planets[plr->orbit].down == 0 ? planets[plr->orbit].shields : 0, '%'));
    }
    put_at(11, col, spr("Missile Stock: %s", planets[plr->orbit].missiles > 0 ? "YES" : "NO"));
    flush_text(usn);
    put_at(12, col, spr("Torpedo Stock: %s", planets[plr->orbit].torps > 0 ? "YES" : "NO"));
    put_at(13, col, spr("  Decoy Stock: %s", planets[plr->orbit].decoys > 0 ? "YES" : "NO"));
    if (is_sysop(me)) {
        put_at(14, col, spr("     Planet #: %d", plr->orbit));
    }
    flush_text(usn);
    prompt("", usn);
}

int bearing_to(int heading, int angle)
{
    int bearing;

    if (angle == 0) {
        angle = 360;
    }
    bearing = angle - heading;
    if (heading == 0) {
        if (angle == 360) {
            angle = 0;
        }
        bearing = angle;
    }
    if (bearing < 0) {
        bearing += 360;
    }
    return(bearing);
}

void name_damage(int usn, int target)
{
    int damage;
    struct player *plr;

    plr = &players[usn];
    damage = ships[target].damage;
    if (damage == 0) {
        strcpy(plr->dmgtxt, "None");
    } else if (damage > 0 && damage < 5) {
        strcpy(plr->dmgtxt, "Light");
    } else if (damage > 4 && damage < 7) {
        strcpy(plr->dmgtxt, "Mild");
    } else if (damage > 6 && damage < 12) {
        strcpy(plr->dmgtxt, "Heavy");
    } else if (damage > 11 && damage < 14) {
        strcpy(plr->dmgtxt, "Severe");
    } else if (damage > 13) {
        strcpy(plr->dmgtxt, "Grave");
    }
}

void destroy_ship(int attacker, int usn)
{
    int i;
    int taken;
    unsigned long loot;
    struct player *plr;
    struct bank *cap;

    cap = &banks[attacker];
    for (i = 0, plr = players; i < max_players + num_synthoids; i++, plr++) {
        if (can_see(i, i) && plr->lock == usn) {
            plr->lock = -1;
        }
    }
    for (i = max_players + max_synthoids, plr = &players[max_players + max_synthoids]; i < max_players + max_synthoids + num_weapons; i++, plr++) {
        if (can_see(i, i) && plr->trackee == usn) {
            remove_weapon(i);
        }
    }
    taken = square_taken(usn, players[usn].scanx, players[usn].scany);
    if (taken == 0 && on_scanner(players[usn].scanx, players[usn].scany)) {
        set_color(0, 0);
        put_at(players[usn].scany + 2, players[usn].scanx + 24, " ");
        show_sector(usn, 1, usn);
    } else if (players[usn].overlap != -1) {
        set_color(0, 0);
        put_at(players[usn].scany + 2, players[usn].scanx + 24, spr("%c", players[usn].overlap + 'A'));
        show_sector(usn, 1, usn);
    }
    sprintf(line, "Ship %s was just destroyed by %s!", spr("%c", usn + 'A'), cap->userid);
    tell_sector(line, attacker);
    sprintf(line, "Congrats Sir! You just destroyed ship %s!", spr("%c", usn + 'A'));
    add_message(line, attacker);
    home_cursors(usn, 1);
    players[usn].flags &= ~(PF_INGAME | PF_NOENERGY);
    if (usn != attacker) {
        loot = banks[usn].dolcar > 100 ? random_long(banks[usn].dolcar / 10) : 0;
        cap->dolcar += random_to(12000) + 20000 + loot;
        if (loot > 0) {
            banks[usn].dolcar -= loot;
        }
        cap->score += 25;
        save_player(attacker);
        show_dolcar(attacker);
    }
}

void clear_screen(int usn)
{
    int row;

    prf("\x1b[0;1;37;4%dm", 0);
    for (row = 0; row < 17; row++) {
        prf("\x1b[%d;%dH\x1b[K", row, 0);
        flush_text(usn);
    }
}

int distance(long dy, long dx, int angle)
{
    double x;
    double y;
    double degrees;
    int range;
    int dist;

    if (dy == 0 && dx == 0) {
        return(-1);
    }
    x = dx;
    y = dy;
    if (angle == 0) {
        dist = sqrt(x * x + y * y);
        return(dist);
    }
    degrees = atan2(x, y) * (180.0 / 3.14592654);
    if (degrees > 0.0) {
        degrees += 0.5;
    } else if (degrees < 0.0) {
        degrees -= 0.5;
    }
    range = degrees;
    if (range < 0) {
        range += 360;
    }
    return(range);
}

int can_see(int usn, int target)
{
    struct ship *shp;

    if (usn >= 0 && players[usn].flags & PF_INGAME && (usn >= max_players || channels[usn] != -1) && (target >= max_players || target == -1 || channels[target] != -1)) {
        if (target == -1 && usn < max_players && our_state() == user[channels[usn]].state && user[channels[usn]].substt == ST_PLAY) {
            return(1);
        }
        if (target != -1) {
            shp = &ships[target];
            if (shp->secx == ships[usn].secx && shp->secy == ships[usn].secy && (usn >= max_players || our_state() == user[channels[usn]].state && user[channels[usn]].substt == ST_PLAY)) {
                return(1);
            }
        }
    }
    return(0);
}

void combat_tick()
{
    int target;
    int usn;
    int synthoid;
    int range;
    int y;
    int taken;
    long dx;
    long dy;
    struct ship *shp;
    struct player *plr;
    int angle;
    int x;

    if (num_synthoids + 1 <= max_synthoids) {
        synthoid = max_players + num_synthoids;
        new_synthoid(synthoid);
        x = ships[synthoid].secx;
        y = ships[synthoid].secy;
        taken = sector_taken(synthoid, x, y);
        if (taken == 0 && in_galaxy(x, y)) {
            set_color(1, 0);
            put_at(y + 2, x + x + 1, "Ü");
            show_sector(-1, 0, synthoid);
            home_cursors(-1, 0);
        }
        num_synthoids++;
    }
    for (usn = max_players, shp = &ships[max_players], plr = &players[max_players]; usn < max_players + max_synthoids + num_decoys + MAXWPN; usn++, shp++, plr++) {
        for (target = 0; target < max_players + max_synthoids + num_weapons; target++) {
            if ((target >= max_players || channels[target] != -1) && (!is_weapon(usn) || target == plr->trackee) && (!is_weapon(target) || !is_weapon(usn) || shp->class == CLS_DECOY) && usn != target && can_see(target, usn) && (!is_synthoid(usn) || !is_weapon(target)) && (!is_synthoid(usn) || !is_synthoid(target))) {
                dx = ships[target].xpos - shp->xpos;
                dy = shp->ypos - ships[target].ypos;
                range = distance(dy, dx, 0);
                angle = distance(dy, dx, 1);
                switch (shp->class) {
                case CLS_DECOY:
                    decoy_tick(usn, target, angle, range);
                    break;
                case CLS_RAIDER:
                case CLS_ROAMER:
                    synthoid_tick(usn, target, angle, range);
                    break;
                case CLS_MISSILE:
                case CLS_TORPEDO:
                    weapon_tick(usn, target, angle, range);
                    break;
                }
            }
        }
    }
    rtkick(5, combat_tick);
}

void synthoid_tick(int synth, int target, int angle, int range)
{
    struct ship *shp;
    struct cargo *crg;
    struct player *plr;

    shp = &ships[synth];
    plr = &players[synth];
    crg = &cargoes[synth];
    plr->lock = target;
    if (range < 2000 && !(shp->flags & SF_SHIELDS)) {
        switch_shields(synth);
    }
    if (range <= 1500 && shp->warp != 0) {
        plr->newwarp = plr->accel = shp->warp = 0;
    }
    if (range > 1500) {
        shp->heading = plr->newhead = angle;
        if (shp->warp != 1) {
            plr->newwarp = plr->accel = shp->warp = 1;
        }
    }
    if (range > 8000 && (shp->class == CLS_RAIDER || shp->flags & SF_ANGRY)) {
        mail_sent = 1;
        sprintf(line, "From Ship %s: Ye' life is in danger! Backoff!", spr("%c", synth + 'A'));
        add_message(line, target);
    }
    if ((shp->class == CLS_RAIDER || shp->flags & SF_ANGRY) && range < 4000) {
        switch (random_to(4)) {
        case 1:
            if (plr->lock != -1 && !is_cloaked(target) && range <= 2500) {
                crg->focus = range / 500 + 1;
                fire_phaser(synth);
                plr->lock = -1;
            }
            break;
        case 2:
            plr->target = target;
            fire_missile(synth);
            fire_decoys(synth);
            break;
        case 3:
            plr->target = target;
            fire_torpedo(synth);
            fire_decoys(synth);
            break;
        }
    }
    if (!count_players(synth)) {
        shp->heading = plr->newhead = random_to(359);
        plr->newwarp = 1;
        plr->newwarp = plr->accel = shp->warp = 1;
        shp->flags &= ~(SF_SHIELDS | SF_ANGRY);
    }
}

void weapon_tick(int weapon, int target, int angle, int range)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[weapon];
    plr = &players[weapon];
    if (range > 1) {
        shp->heading = plr->newhead = angle;
    }
    if (range <= 250) {
        sprintf(line, "System reports indicate we have been hit by a %s, Sir!", classes[shp->class].name);
        add_message(line, target);
        sprintf(line, "Ship %s has been hit by a %s!", spr("%c", target + 'A'), classes[shp->class].name);
        tell_sector(line, target);
        hit_ship(plr->owner, shp->class == CLS_MISSILE ? 4 : 3, target);
        remove_weapon(weapon);
    } else if ((shp->class == CLS_MISSILE ? 4000 : 3000) < range) {
        lose_lock(weapon, target);
    }
}

void decoy_tick(int decoy, int target, int angle, int range)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[decoy];
    plr = &players[decoy];
    if (range > 1) {
        shp->heading = plr->newhead = angle;
    }
    if (range < 500) {
        sprintf(line, "A decoy has destroyed one of our weapons, Sir!");
        add_message(line, players[target].owner);
        sprintf(line, "One of our decoys has destroyed a %s, Sir!", &classes[ships[target].class]);
        add_message(line, plr->owner);
        remove_decoy(decoy);
        remove_weapon(target);
    } else if (range > 2000) {
        sprintf(line, "One of our decoys has lost lock, Sir!");
        add_message(line, plr->owner);
        remove_decoy(decoy);
    }
}

int count_players(int usn)
{
    int i;
    int count;

    for (i = 0, count = 0; i < max_players + num_synthoids; i++) {
        if (can_see(i, usn)) {
            count++;
        }
    }
    return(count);
}

void new_synthoid(int usn)
{
    int i;
    int n;
    int x;
    int y;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    setmem(shp, SHKSIZ, 0);
    strcpy(shp->key, spr("Synbot %s", spr("%c", num_synthoids + 'A')));
    shp->heading = plr->newhead = random_to(359);
    shp->class = random_to(2) == 1 ? CLS_RAIDER : CLS_ROAMER;
    plr->newwarp = 2;
    plr->accel = 0;
    shp->secx = random_to(GALWID);
    shp->secy = random_to(GALHGT);
    shp->ypos = random_to(SECSIZ);
    shp->xpos = random_to(SECSIZ);
    plr->flags = plr->dspflg = 0;
    shp->flags = 0;
    plr->flags |= PF_INGAME;
    shp->crew = CREW_ALL;
    shp->decoys = 32767;
    for (i = 0; i < 4; i++) {
        plr->bases[i] = -1;
        plr->hits[i] = 1;
    }
    for (i = 0, n = 0; i < num_planets; i++) {
        if (planets[i].secx == shp->secx && planets[i].secy == shp->secy) {
            x = atoi(spr("%2d", planets[i].xpos / SQRWID + 1));
            y = atoi(spr("%2d", planets[i].ypos / SQRHGT + 1));
            if (on_scanner(x, y)) {
                set_color(6, 0);
                put_at(y + 2, x + 24, spr("%c", n + '1'));
                flush_text(usn);
            }
            plr->bases[n] = i;
            n++;
        }
    }
}

void launch_weapon(int usn, int class, int target, int angle)
{
    int weapon;
    struct ship *shp;

    shp = &ships[usn];
    if (num_weapons + 1 <= MAXWPN) {
        weapon = max_players + max_synthoids + num_weapons;
        setmem(&ships[weapon], SHKSIZ, 0);
        strcpy(ships[weapon].key, shp->key);
        ships[weapon].heading = players[weapon].newhead = angle;
        ships[weapon].class = class;
        players[weapon].newwarp = classes[class].warp;
        players[weapon].accel = 0;
        ships[weapon].secx = shp->secx;
        ships[weapon].secy = shp->secy;
        ships[weapon].ypos = shp->ypos;
        ships[weapon].xpos = shp->xpos;
        players[weapon].trackee = target;
        players[weapon].owner = usn;
        players[weapon].flags |= PF_INGAME;
        num_weapons++;
        if (can_see(usn, usn) && usn < max_players) {
            if (class == CLS_MISSILE) {
                shp->missiles--;
                show_missiles(usn);
            } else if (class == CLS_TORPEDO) {
                shp->torps--;
                show_torpedoes(usn);
            }
        }
    }
}

void launch_decoy(int usn, int target, int angle)
{
    int decoy;
    struct ship *shp;

    shp = &ships[usn];
    if (num_decoys + 1 <= MAXWPN) {
        decoy = max_players + max_synthoids + num_decoys + MAXWPN;
        setmem(&ships[decoy], SHKSIZ, 0);
        strcpy(ships[decoy].key, shp->key);
        ships[decoy].heading = players[decoy].newhead = angle;
        ships[decoy].class = CLS_DECOY;
        players[decoy].newwarp = 2;
        players[decoy].accel = 0;
        ships[decoy].secx = shp->secx;
        ships[decoy].secy = shp->secy;
        ships[decoy].ypos = shp->ypos;
        ships[decoy].xpos = shp->xpos;
        players[decoy].trackee = target;
        players[decoy].owner = usn;
        players[decoy].flags |= PF_INGAME;
        shp->decoys--;
        num_decoys++;
        if (can_see(usn, usn) && usn < max_players) {
            show_decoys(usn);
        }
    }
}

void remove_weapon(int weapon)
{
    int i;
    struct player *plr;

    for (i = max_players + max_synthoids + 15, plr = &players[max_players + max_synthoids + 15]; i < max_players + max_synthoids + num_decoys + MAXWPN; i++, plr++) {
        if (can_see(i, weapon) && plr->trackee == weapon) {
            sprintf(line, "A decoy has lost lock on its target, Sir!");
            add_message(line, plr->owner);
            remove_decoy(i);
        }
    }
    if (max_players + max_synthoids + 14 != weapon) {
        memcpy(&ships[weapon], &ships[max_players + max_synthoids + (MAXWPN - 1)], sizeof(struct ship));
        players[max_players + max_synthoids + (MAXWPN - 1)].flags &= ~PF_INGAME;
        num_weapons--;
        return;
    }
    players[max_players + max_synthoids + (MAXWPN - 1)].flags &= ~PF_INGAME;
    num_weapons--;
}

void remove_decoy(int decoy)
{
    if (max_players + max_synthoids + num_decoys + (MAXWPN - 1) != decoy) {
        memcpy(&ships[decoy], &ships[max_players + max_synthoids + num_decoys + (MAXWPN - 1)], sizeof(struct ship));
        players[max_players + max_synthoids + num_decoys + (MAXWPN - 1)].flags &= ~PF_INGAME;
    } else {
        players[max_players + max_synthoids + num_decoys + (MAXWPN - 1)].flags &= ~PF_INGAME;
    }
    num_decoys--;
}

void free_player(int usn)
{
    players[usn].flags &= ~PF_INGAME;
    channels[usn] = -1;
    num_players--;
}

int is_synthoid(int usn)
{
    struct ship *shp;

    shp = &ships[usn];
    if (shp->class == CLS_RAIDER || shp->class == CLS_ROAMER) {
        return(1);
    }
    return(0);
}

int is_weapon(int usn)
{
    struct ship *shp;

    shp = &ships[usn];
    if (shp->class == CLS_MISSILE || shp->class == CLS_TORPEDO || shp->class == CLS_DECOY) {
        return(1);
    }
    return(0);
}

int is_docked(int usn)
{
    if (players[usn].flags & PF_ORBIT || players[usn].flags & PF_DOCKED || players[usn].flags & PF_TRADING || players[usn].flags & (PF_ORBIT | PF_DOCKED | PF_NOENERGY | PF_TRADING)) {
        return(1);
    }
    return(0);
}

int base_at(int usn, int key)
{
    struct player *plr;
    int slot;

    plr = &players[usn];
    plr->orbslot = slot = key - 49;
    return(plr->bases[slot]);
}

void queue_command(int usn, int command)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->ncmds < 10) {
        btuinj(channels[usn], NEXTCMD);
        plr->cmdq[plr->ncmds] = command;
        plr->ncmds++;
    }
}

void save_planet(int number)
{
    setbtv(planet_file);
    if (obtbtv(&tmp_planet, &number, 5, 5)) {
        updbtv(&planets[number]);
    }
}

void save_player(int usn)
{
    struct ship *shp;
    struct cargo *crg;
    struct bank *cap;

    shp = &ships[usn];
    crg = &cargoes[usn];
    cap = &banks[usn];
    setbtv(ship_file);
    if (obtbtv(&tmp_ship, shp->key, 0, 5)) {
        updbtv(&ships[usn]);
    }
    setbtv(cargo_file);
    if (obtbtv(&tmp_cargo, crg->key, 0, 5)) {
        updbtv(&cargoes[usn]);
    }
    setbtv(bank_file);
    if (obtbtv(&tmp_bank, cap->userid, 0, 5)) {
        updbtv(&banks[usn]);
    }
}

int is_sysop(int usn)
{
    struct bank *cap;

    cap = &banks[usn];
    if (sameas(cap->userid, "Sysop")) {
        return(1);
    }
    return(gen_haskey(syskey, channels[usn], &user[channels[usn]]));
}

void show_text(int msgnum, int usn)
{
    setmbk(catalog);
    prfmsg(msgnum);
    flush_text(usn);
}

void beep(int usn)
{
    if (can_see(usn, usn) && usn < max_players) {
        prf("%c%c", 7, 7);
        flush_text(usn);
    }
}

int tax_on(int price, int base)
{
    int tax;

    if (planets[base].tax < 1) {
        return(0);
    }
    tax = price * planets[base].tax;
    return(abs(tax / 100) + 1);
}

int is_cloaked(int usn)
{
    struct ship *shp;

    shp = &ships[usn];
    if (shp->flags & SF_CLOAK || shp->flags & SF_CLOAK) {
        return(1);
    }
    return(0);
}

int is_hidden(int usn)
{
    struct ship *shp;

    shp = &ships[usn];
    if (shp->flags & SF_CLOAK && shp->warp <= 1) {
        return(1);
    }
    return(0);
}

void announce(int usn)
{
    struct ship *shp;
    struct bank *cap;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    cap = &banks[usn];
    sprintf(line, "Ship %s, commanded by %s has just warped in!", spr("%c", usn + 'A'), cap->userid);
    broadcast(line, usn);
    plr->scanx = shp->secx;
    plr->scany = shp->secy;
}

int use_energy(int usn, int amount, int warn)
{
    struct ship *shp;

    if (usn >= max_players) {
        return(1);
    }
    shp = &ships[usn];
    if (shp->energy >= amount) {
        shp->energy -= amount;
        return(1);
    }
    if (shp->pods > 1) {
        open_pod(usn, amount);
        return(1);
    }
    if (warn == 1) {
        add_message("You are out of energy pods, Sir!  Better radio for help!", usn);
    }
    if (shp->warp > 1) {
        stop_ship(usn);
    }
    if (shp->flags & SF_CLOAK) {
        add_message("Cloaking is being disabled due to power shortages, Sir!", usn);
        shp->flags &= ~SF_CLOAK;
        show_cloak(usn);
    }
    if (shp->flags & SF_SHIELDS) {
        add_message("Shields are being shut down due to lack of power, Sir!", usn);
        shp->flags &= ~SF_SHIELDS;
        show_shields(usn, 0);
    }
    return(0);
}

void stop_ship(int usn)
{
    struct player *plr;

    plr = &players[usn];
    plr->newwarp = plr->accel = 0;
}

void open_pod(int usn, int amount)
{
    struct ship *shp;

    shp = &ships[usn];
    shp->pods--;
    shp->energy = 28000 - amount;
    show_pods(usn);
    add_message("An energy pod is being disposed of Sir!", usn);
}

void flush_text(int usn)
{
    if (usn < max_players && channels[usn] != -1) {
        outprf(channels[usn]);
    }
    clrprf();
}

void destruct_tick(int usn)
{
    struct ship *shp;
    struct cargo *crg;

    shp = &ships[usn];
    crg = &cargoes[usn];
    if (shp->flags & SF_DESTRUCT) {
        crg->fuse--;
        if (crg->fuse < 1) {
            hit_ship(usn, 50, usn);
        }
        sprintf(line, "*** WARNING:  Ship destruct in %d seconds, hit '!' to ABORT!", crg->fuse * 5);
        add_message(line, usn);
    }
}

void raw_output(int usn)
{
    btupbc(channels[usn], 0);
    btuxnf(channels[usn], 0, 0);
}

void restore_output(int channel)
{
    int savusr;

    savusr = usrnum;
    usrnum = channel;
    rstrxf();
    usrnum = savusr;
}

void show_story(int usn)
{
    close_story(usn);
    if ((players[usn].story = fopen("swigal.txt", "rb")) != NULL) {
        user[channels[usn]].substt = ST_STORY;
        players[usn].nlines = 0;
        btuinj(channels[usn], CYCLE);
    } else {
        show_text(ENDGA, usn);
        user[channels[usn]].substt = ST_RETURN;
    }
}

void manual_done(int aborted)
{
    usrptr->state = our_number;
    setmbk(catalog);
    prfmsg(PAUSED);
    prfmsg(usrptr->substt = aborted ? 0 : 0);
}

void read_story(int usn)
{
    int ch;

    if (btuoba(channels[usn]) >= 500) {
        if ((ch = fgetc(players[usn].story)) == EOF) {
            close_story(usn);
            show_text(ENDGA, usn);
            user[channels[usn]].substt = ST_RETURN;
        } else {
            if (ch != 10) {
                prf("%c", ch);
                outprf(channels[usn]);
            }
            if (ch == 13) {
                players[usn].nlines++;
                if (players[usn].nlines == 21) {
                    show_text(PAUSED, usn);
                    user[channels[usn]].substt = ST_PAUSED;
                    return;
                }
            }
            btuinj(channels[usn], CYCLE);
        }
    } else {
        btuinj(channels[usn], CYCLE);
    }
}

void close_story(int usn)
{
    if (players[usn].story != NULL) {
        fclose(players[usn].story);
        players[usn].story = NULL;
    }
}

void ask_warp(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (!(shp->crew & CREW_CAPTAIN)) {
        sprintf(line, "You lack a captain to OK the orders to go to warp, Sir!");
        add_message(line, usn);
    } else if (plr->inmode == IN_NONE) {
        sprintf(line, "Enter warp speed (0-%d): ", shp->energy > 100 ? classes[shp->class].warp : 1);
        prompt(line, usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_WARP;
        plr->maxlen = 2;
        plr->limit = shp->energy > 100 ? classes[shp->class].warp : 1;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void ask_heading(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Enter new heading (0-359): ", usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_TURN;
        plr->maxlen = 3;
        plr->limit = 359;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void switch_scan(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (plr->view == 0) {
        clear_screen(usn);
        show_text(GALWAR, usn);
        plr->view = 1;
        draw_sector(usn);
        if (plr->lock != -1) {
            scan_labels(usn, 1);
        }
    } else if (plr->view == 1) {
        plr->view = 0;
        clear_screen(usn);
        draw_galaxy(usn);
        prompt("", usn);
        shp->flags |= SF_RELOCK;
    }
}

void ask_scan(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->view == 0) {
        sprintf(line, "Sorry, You can not use scanners while in LONG RANGE SCAN! Press 'Z'.");
        add_message(line, usn);
    } else if (plr->inmode == IN_NONE) {
        prompt("Enter ship or planet to scan: ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKSCAN;
    }
}

void ask_lock(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (plr->view == 0) {
        sprintf(line, "Sorry, You can not use lock in LONG RANGE SCAN! Press 'Z'.");
        add_message(line, usn);
    } else if (!(shp->crew & CREW_GENERAL)) {
        sprintf(line, "Sorry Sir, you lack a tactics specialist (GENERAL)");
        add_message(line, usn);
    } else if (plr->inmode == IN_NONE) {
        if (plr->lock != -1) {
            sprintf(line, "Ship lock lost, Sir!");
            add_message(line, usn);
            plr->lock = -1;
        }
        prompt("Enter ship to lock on to (Enter to Exit): ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKLOCK;
    }
}

void ask_phaser(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        sprintf(line, "Enter Phaser magnitude (1-%d): ", classes[shp->class].phasers);
        prompt(line, usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_SETPHASER;
        plr->maxlen = 1;
        plr->limit = (long)classes[shp->class].phasers;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void ask_move_planet(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Enter planet # to change: ", usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKMOVE;
        plr->maxlen = 3;
        plr->limit = (long)(num_planets - 1);
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void ask_move_x(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Enter new x coordinate: ", usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKMOVEX;
        plr->maxlen = 2;
        plr->limit = 38L;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void ask_move_y(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Enter new y coordinate: ", usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKMOVEY;
        plr->maxlen = 2;
        plr->limit = 12L;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void switch_shields(int usn)
{
    struct ship *shp;

    shp = &ships[usn];
    if (shp->energy < 100) {
        sprintf(line, "You can't operate shields without power, Sir!");
        add_message(line, usn);
    } else if (shp->warp > 1) {
        sprintf(line, "Shields are not functional in warp, Sir!");
        add_message(line, usn);
    } else if (shp->broken & BROKEN_SHIELDS) {
        sprintf(line, "Shields are not functional at the moment, Sir!");
        add_message(line, usn);
    } else if (shp->flags & SF_SHIELDS) {
        sprintf(line, "Shields are now down, Sir!");
        add_message(line, usn);
        shp->flags &= ~SF_SHIELDS;
        show_shields(usn, 0);
    } else {
        sprintf(line, "Shields are coming online, Sir!");
        add_message(line, usn);
        shp->flags |= SF_SHIELDS;
        show_shields(usn, -1);
    }
}

void fire_decoys(int usn)
{
    int i;
    int angle;
    int count;
    long dx;
    long dy;
    struct ship *shp;
    struct ship *other;
    struct player *plr;

    shp = &ships[usn];
    if (!(shp->crew & CREW_GENERAL)) {
        sprintf(line, "Sorry Sir, you lack a defense specialist (GENERAL)");
    } else if (shp->decoys == 0) {
        sprintf(line, "We are out of decoys, Sir. Prepare to die!");
    } else if (decoys_out(usn) > 3) {
        sprintf(line, "You must wait for some of your decoys to lose lock, Sir!");
    } else {
        for (i = max_players + max_synthoids, count = 0, other = &ships[max_players + max_synthoids], plr = &players[max_players + max_synthoids]; i < max_players + max_synthoids + num_weapons; i++, other++, plr++) {
            if (can_see(i, usn) && plr->trackee == usn && decoys_out(usn) < 3 && shp->decoys >= 1) {
                dx = other->xpos - shp->xpos;
                dy = shp->ypos - other->ypos;
                angle = distance(dy, dx, 1);
                launch_decoy(usn, i, angle);
                count++;
            }
        }
        if (count == 0) {
            sprintf(line, "There are no missiles or torpedoes tracking you at the moment, Sir!");
        } else {
            sprintf(line, "Weapon systems report %d %s been launched, Sir!", count, count == 1 ? "decoy has" : "decoys have");
        }
    }
    add_message(line, usn);
}

void clear_window(int usn, int side, int full)
{
    int row;

    for (row = full == 0 ? 6 : 3; row < 15; row++) {
        if (full == 0) {
            blank_field(row, side == 0 ? 14 : 70, 0, 9);
            flush_text(usn);
        } else {
            blank_field(row, side == 0 ? 2 : 58, 0, 22);
            flush_text(usn);
        }
    }
}

void scan_labels(int usn, int side)
{
    int col;

    if (side == 0) {
        col = 3;
    } else {
        col = 59;
    }
    put_at(3, col, "Scan for ship:");
    put_at(5, col, "     Ship:");
    flush_text(usn);
    put_at(6, col, "   Sector:");
    put_at(7, col, "  Heading:");
    put_at(8, col, "     Warp:");
    flush_text(usn);
    put_at(9, col, "  Shields:");
    put_at(10, col, " Distance:");
    put_at(11, col, "  Bearing:");
    flush_text(usn);
    put_at(12, col, "ABS Angle:");
    put_at(13, col, "   Damage:");
    put_at(14, col, "   Lockon:");
    flush_text(usn);
}

void scan_ship(int usn, int side, int target)
{
    int col;
    long dx;
    long dy;
    int angle;
    struct ship *shp;
    struct player *plr;
    int range;

    shp = &ships[usn];
    plr = &players[usn];
    if (plr->view == 1) {
        if (side == 0) {
            col = 14;
        } else {
            col = 70;
        }
        set_color(7, 0);
        if (plr->lock == -1 || shp->flags & SF_RELOCK || plr->cmd == CMD_ASKSCAN) {
            shp->flags &= ~SF_RELOCK;
            put_at(3, col + 4, spr("%c", target + 'A'));
            put_at(5, col, spr("%s", &classes[ships[target].class]));
            flush_text(usn);
        }
        put_at(6, col, spr("%-2d,%-2d", ships[target].secx, ships[target].secy));
        put_at(7, col, spr("%-3d", ships[target].heading));
        put_at(8, col, spr("%-2d", ships[target].warp));
        flush_text(usn);
        put_at(9, col, spr("%-4s", ships[target].flags & SF_SHIELDS ? "UP" : "DOWN"));
        dx = ships[target].xpos - shp->xpos;
        dy = shp->ypos - ships[target].ypos;
        range = distance(dy, dx, 0);
        put_at(10, col, spr("%-4d", range == -1 ? 0 : range));
        angle = distance(dy, dx, 1);
        put_at(11, col, spr("%-3d", bearing_to(shp->heading, angle)));
        flush_text(usn);
        put_at(12, col, spr("%-3d", angle));
        name_damage(usn, target);
        put_at(13, col, spr("%-8s", plr->dmgtxt));
        put_at(14, col, spr("%-3s", players[target].lock == usn ? "YES" : "NO "));
        flush_text(usn);
        prompt("", usn);
    }
}

void show_heading(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (!(plr->flags & PF_NOPANEL) && plr->panel == 1) {
            set_color(6, 0);
            put_at(21, 30, spr("%-3d", shp->heading));
            home_cursor(usn);
        }
    }
}

void show_shields(int usn, int percent)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(19, 14, spr("%-2d%s", percent == -1 ? shp->shields * 10 : percent, "%"));
            home_cursor(usn);
        }
    }
}

void show_phasers(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(20, 14, spr("%-3d%s", shp->phasers, "%"));
            home_cursor(usn);
        }
    }
}

void show_warp(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(19, 33, spr("%-2d", shp->warp));
            home_cursor(usn);
        }
    }
}

void show_energy(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (!(plr->flags & PF_NOENERGY)) {
            if (shp->pods > 0 && shp->energy < 1) {
                open_pod(usn, 0);
            }
            if (plr->panel == 1) {
                set_color(6, 0);
                put_at(20, 30, spr("%-5d", shp->energy));
                home_cursor(usn);
            }
        }
    }
}

void show_position(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (!(plr->flags & PF_NOPANEL) && plr->panel == 1) {
            set_color(6, 0);
            put_at(22, 30, spr("%-2d,%-2d", shp->secx, shp->secy));
            home_cursor(usn);
        }
    }
}

void show_cloak(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(21, 14, spr("%-3s", shp->flags & SF_CLOAK ? "ON" : "OFF"));
            home_cursor(usn);
        }
    }
}

void show_damage(int usn, int target)
{
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            name_damage(usn, target);
            put_at(22, 14, spr("%-8s", plr->dmgtxt));
            home_cursor(usn);
        }
    }
}

void show_dolcar(int usn)
{
    struct bank *cap;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        cap = &banks[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(18, 50, spr("%-8ld", cap->dolcar));
            home_cursor(usn);
        }
    }
}

void show_torpedoes(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(19, 50, spr("%-3d", shp->torps));
            home_cursor(usn);
        }
    }
}

void show_missiles(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(20, 50, spr("%-3d", shp->missiles));
            home_cursor(usn);
        }
    }
}

void show_decoys(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(21, 50, spr("%-3d", shp->decoys));
            home_cursor(usn);
        }
    }
}

void show_workers(int usn)
{
    struct cargo *crg;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        crg = &cargoes[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(22, 50, spr("%-5ld", crg->workers));
            home_cursor(usn);
        }
    }
}

void show_lasers(int usn)
{
    struct cargo *crg;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        crg = &cargoes[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(19, 64, spr("%-3d", crg->lasers));
            home_cursor(usn);
        }
    }
}

void show_bombs(int usn)
{
    struct cargo *crg;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        crg = &cargoes[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(21, 64, spr("%-3d", crg->bombs));
            home_cursor(usn);
        }
    }
}

void show_pdms(int usn)
{
    struct cargo *crg;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        crg = &cargoes[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(22, 64, spr("%-3d", crg->pdms));
            home_cursor(usn);
        }
    }
}

void show_pods(int usn)
{
    struct ship *shp;
    struct player *plr;

    if (can_see(usn, usn) && usn < max_players) {
        shp = &ships[usn];
        plr = &players[usn];
        if (plr->panel == 1) {
            set_color(6, 0);
            put_at(20, 64, spr("%-3d", shp->pods));
            home_cursor(usn);
        }
    }
}

void lock_on(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (plr->lockreq == usn) {
        sprintf(line, "You can't lock onto your own ship, Sir!");
        add_message(line, usn);
    } else {
        sprintf(line, "Ship %s has lock on us, Sir!", spr("%c", usn + 'A'));
        add_message(line, plr->lockreq);
        plr->lock = plr->lockreq;
        sprintf(line, "Weapon tracking systems locked on to ship %s, Sir!", spr("%c", plr->lockreq + 'A'));
        add_message(line, usn);
        shp->flags |= SF_RELOCK;
        if (shp->flags & SF_RIGHT) {
            clear_window(usn, 0, 1);
            scan_labels(usn, 0);
            scan_ship(usn, 0, plr->lock);
        } else {
            clear_window(usn, 1, 1);
            scan_labels(usn, 1);
            scan_ship(usn, 1, plr->lock);
        }
    }
}

void turn_ship(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (!(shp->crew & CREW_NAV)) {
        sprintf(line, "Sorry Sir, you lack a navigation specialist (NAV)");
        add_message(line, usn);
    } else if (atoi(plr->input) < 0 || atoi(plr->input) > 359) {
        sprintf(line, "Heading (%d) out of range, Sir!", atoi(plr->input));
        add_message(line, usn);
    } else {
        sprintf(line, "Turning to heading %d, Sir.", atoi(plr->input));
        add_message(line, usn);
        plr->newhead = atoi(plr->input);
    }
}

void set_phaser(int usn)
{
    struct ship *shp;
    struct cargo *crg;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    crg = &cargoes[usn];
    if (classes[shp->class].phasers == 0) {
        sprintf(line, "This ship class doesn't support phasers, Sir!");
        add_message(line, usn);
    } else if (atoi(plr->input) < 1 || atoi(plr->input) > classes[shp->class].phasers) {
        sprintf(line, "Phaser focus (%d) out of range, Sir!", atoi(plr->input));
        add_message(line, usn);
    } else {
        sprintf(line, "Phaser magnitude %d selected, Sir.", atoi(plr->input));
        add_message(line, usn);
        crg->focus = atoi(plr->input);
    }
}

void fire_missile(int usn)
{
    int angle;
    long dx;
    long dy;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (!(shp->crew & CREW_GENERAL)) {
        sprintf(line, "Sorry Sir, you lack a weapons specialist (GENERAL)");
        add_message(line, usn);
    } else if (is_cloaked(plr->target)) {
        sprintf(line, "Sorry Sir, I cannot locate ship %s!", spr("%c", plr->target + 'A'));
        add_message(line, usn);
    } else if (is_docked(plr->target)) {
        sprintf(line, "Sorry Sir, Ship %s is docked!", spr("%c", plr->target + 'A'));
        add_message(line, usn);
    } else if (weapons_out(usn) > 3) {
        sprintf(line, "Our missile launchers are overheating, Sir!");
        add_message(line, usn);
    } else if (shp->flags & SF_CLOAK) {
        sprintf(line, "Sorry Sir, Weapon systems cannot be fired while cloaking!");
        add_message(line, usn);
    } else if (planets[home_base].secx == shp->secx && planets[home_base].secy == shp->secy) {
        sprintf(line, "You can't fire weapons in the neutral zone, Sir!");
        add_message(line, usn);
    } else if (use_energy(usn, 1500, 1) == 1) {
        dx = ships[plr->target].xpos - shp->xpos;
        dy = shp->ypos - ships[plr->target].ypos;
        angle = distance(dy, dx, 1);
        sprintf(line, "Missile launched at heading %d, Sir!", angle);
        add_message(line, usn);
        sprintf(line, "Ship %s has fired a missile at you, Sir!", spr("%c", usn + 'A'));
        add_message(line, plr->target);
        launch_weapon(usn, CLS_MISSILE, plr->target, angle);
        beep(plr->target);
    }
}

void fire_torpedo(int usn)
{
    int angle;
    long dx;
    long dy;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (!(shp->crew & CREW_GENERAL)) {
        sprintf(line, "Sorry Sir, you lack a weapons specialist (GENERAL)");
        add_message(line, usn);
    } else if (is_cloaked(plr->target)) {
        sprintf(line, "Sorry Sir, I cannot locate ship %s!", spr("%c", plr->target + 'A'));
        add_message(line, usn);
    } else if (is_docked(plr->target)) {
        sprintf(line, "Sorry Sir, Ship %s is docked!", spr("%c", plr->target + 'A'));
        add_message(line, usn);
    } else if (weapons_out(usn) > 3) {
        sprintf(line, "Our torpedo launchers are overheating, Sir!");
        add_message(line, usn);
    } else if (shp->flags & SF_CLOAK) {
        sprintf(line, "Sorry Sir, Weapon systems cannot be fired while cloaking!");
        add_message(line, usn);
    } else if (planets[home_base].secx == shp->secx && planets[home_base].secy == shp->secy) {
        sprintf(line, "You can't fire weapons in the neutral zone, Sir!");
        add_message(line, usn);
    } else {
        dx = ships[plr->target].xpos - shp->xpos;
        dy = shp->ypos - ships[plr->target].ypos;
        angle = distance(dy, dx, 1);
        sprintf(line, "Torpedo launched at heading %d, Sir!", angle);
        add_message(line, usn);
        sprintf(line, "Ship %s has fired a torpedo at you, Sir!", spr("%c", usn + 'A'));
        add_message(line, plr->target);
        launch_weapon(usn, CLS_TORPEDO, plr->target, angle);
        beep(plr->target);
    }
}

void fire_phaser(int usn)
{
    int range;
    long dx;
    long dy;
    struct ship *shp;
    struct cargo *crg;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    crg = &cargoes[usn];
    if (plr->lock == -1) {
        sprintf(line, "Sorry, Sir! You must have weapons lock first before firing!");
        add_message(line, usn);
    } else if (!(shp->crew & CREW_GENERAL)) {
        sprintf(line, "Sorry Sir, you lack a weapons specialist (GENERAL)");
        add_message(line, usn);
    } else if (classes[shp->class].phasers == 0) {
        sprintf(line, "This ship class doesn't support phasers, Sir!");
        add_message(line, usn);
    } else if (is_cloaked(plr->lock)) {
        sprintf(line, "Sorry Sir, I cannot locate ship %s!", spr("%c", plr->lock + 'A'));
        add_message(line, usn);
    } else if (is_docked(plr->lock)) {
        sprintf(line, "Sorry Sir, Ship %s is docked!", spr("%c", plr->lock + 'A'));
        add_message(line, usn);
    } else if (ships[plr->lock].warp > 0) {
        sprintf(line, "Sorry Sir, ship %s is in warp!", spr("%c", plr->lock + 'A'));
        add_message(line, usn);
    } else if (shp->warp > 0) {
        sprintf(line, "Sorry, Sir! Phasers can't be fired from warp!");
        add_message(line, usn);
    } else if (shp->phasers < crg->focus * 10) {
        sprintf(line, "You lack phaser power, Sir! You are only %d percent charged.", shp->phasers);
        add_message(line, usn);
    } else if (shp->flags & SF_CLOAK) {
        sprintf(line, "Sorry Sir, Weapon systems cannot be fired while cloaking!");
        add_message(line, usn);
    } else if (planets[home_base].secx == shp->secx && planets[home_base].secy == shp->secy) {
        sprintf(line, "You can't fire weapons in the neutral zone, Sir!");
        add_message(line, usn);
    } else if (use_energy(usn, 500, 1) == 1) {
        shp->phasers -= crg->focus * 10;
        dx = ships[plr->lock].xpos - shp->xpos;
        dy = shp->ypos - ships[plr->lock].ypos;
        range = distance(dy, dx, 0);
        if (crg->focus * 500 < range) {
            sprintf(line, "Your phaser was fired but proved ineffective, Sir!");
            add_message(line, usn);
        } else if (!(ships[plr->lock].flags & SF_SHIELDS)) {
            sprintf(line, "Your phaser damaged ship %s, Sir!", spr("%c", plr->lock + 'A'));
            add_message(line, usn);
            sprintf(line, "A phaser hit at magnitude %d damaged our ship, Sir!", crg->focus);
            add_message(line, plr->lock);
            hit_ship(usn, 5 - crg->focus + 1, plr->lock);
        } else if (ships[plr->lock].shields >= crg->focus) {
            sprintf(line, "Your phaser hit enemy shields, Sir!");
            add_message(line, usn);
            sprintf(line, "System reports indicate our shields took a hit at %d percent, Sir!", (5 - crg->focus + 1) * 10);
            add_message(line, plr->lock);
            hit_ship(usn, 5 - crg->focus + 1, plr->lock);
        } else if (ships[plr->lock].shields < crg->focus) {
            sprintf(line, "Your phaser knocked out the shields of ship %s, Sir!", spr("%c", plr->lock + 'A'));
            add_message(line, usn);
            sprintf(line, "A phaser hit at magnitude %d knocked out our shields, Sir!", crg->focus);
            add_message(line, plr->lock);
            hit_ship(usn, 5 - crg->focus + 1, plr->lock);
        }
    }
}

void ask_missile(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (shp->missiles == 0) {
        sprintf(line, "We are out of missiles, Sir. Time to restock!");
        add_message(line, usn);
    } else if (weapons_out(usn) > 3) {
        sprintf(line, "Our missile launchers are overheating, Sir!");
        add_message(line, usn);
    } else if (plr->inmode == IN_NONE) {
        prompt("Enter ship to fire missile at: ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKMISSILE;
    }
}

void ask_torpedo(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (shp->torps == 0) {
        sprintf(line, "We are out of torpedoes, Sir. Time to restock!");
        add_message(line, usn);
    } else if (weapons_out(usn) > 3) {
        sprintf(line, "Our torpedo launchers are overheating, Sir!");
        add_message(line, usn);
    } else if (shp->warp > 0) {
        sprintf(line, "Torpedoes can't be fired from warp speed, Sir!");
        add_message(line, usn);
    } else if (plr->inmode == IN_NONE) {
        prompt("Enter ship to fire torpedo at: ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKTORPEDO;
    }
}

void switch_cloak(int usn)
{
    struct ship *shp;

    shp = &ships[usn];
    if (shp->energy < 100) {
        sprintf(line, "You can't use cloaking without power, Sir!");
        add_message(line, usn);
    } else if (classes[shp->class].cloak == 0) {
        sprintf(line, "This ship class doesn't support cloaking, Sir!");
        add_message(line, usn);
    } else if (!(shp->crew & CREW_GENERAL)) {
        sprintf(line, "Sorry Sir, you lack a tactics specialist (GENERAL)");
        add_message(line, usn);
    } else {
        if (shp->flags & SF_CLOAK) {
            shp->flags &= ~(SF_CLOAK | SF_CLKCHG);
            cloak_sector(shp->secx, shp->secy, shp->secx, shp->secy, usn);
            shp->flags |= SF_CLKCHG;
        } else {
            shp->flags |= SF_CLOAK | SF_CLKCHG;
            cloak_sector(shp->secx, shp->secy, shp->secx, shp->secy, usn);
        }
        plot_ship(usn);
        show_cloak(usn);
    }
}

void set_warp(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if ((long)atoi(plr->input) > plr->limit || atoi(plr->input) < 0) {
        sprintf(line, "Warp speed %d out of range, Sir!", atoi(plr->input));
        add_message(line, usn);
    } else if (atoi(plr->input) == shp->warp) {
        sprintf(line, "We are all ready at warp %d, Sir.", shp->warp);
        add_message(line, usn);
    } else {
        if (!atoi(plr->input)) {
            sprintf(line, "Full stop selected, Sir.");
        } else {
            sprintf(line, "Adjusting speed to warp %d, Sir.", atoi(plr->input));
        }
        add_message(line, usn);
        plr->accel = 0;
        plr->newwarp = atoi(plr->input);
    }
}

void move_planet(int usn)
{
    struct player *plr;

    plr = &players[usn];
    setbtv(planet_file);
    if (obtbtv(&tmp_planet, &plr->chgpln, 5, 5)) {
        tmp_planet.secx = plr->chgx;
        tmp_planet.secy = plr->chgy;
        updbtv(&tmp_planet);
        memcpy(&planets[plr->chgpln], &tmp_planet, 96);
        sprintf(line, "Planet #%d updated, Sir!", plr->chgpln);
        add_message(line, usn);
    }
}

void ask_orbit(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->view == 0) {
        sprintf(line, "Sorry, You can not orbit while in LONG RANGE SCAN! Press 'Z'.");
        add_message(line, usn);
    } else if (plr->inmode == IN_NONE) {
        prompt("Enter planet letter to orbit: ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKORBIT;
    }
}

void scan_base(int usn)
{
    int angle;
    int range;
    long dx;
    long dy;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    dx = planets[plr->orbit].xpos - shp->xpos;
    dy = shp->ypos - planets[plr->orbit].ypos;
    range = distance(dy, dx, 0);
    angle = distance(dy, dx, 1);
    clear_window(usn, 0, 1);
    show_base(usn, range, angle, bearing_to(shp->heading, angle));
}

void dock_left(int usn)
{
    clear_window(usn, 0, 1);
    queue_command(usn, CMD_DOCK2);
}

void dock_right(int usn)
{
    clear_window(usn, 1, 1);
    queue_command(usn, CMD_DOCK3);
}

void dock(int usn)
{
    struct player *plr;

    dock_menu(usn);
    plr = &players[usn];
    plr->flags |= PF_DOCKED;
    set_keys(usn, KEYS_DOCK);
}

void ask_claim(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        sprintf(line, "This %s is unclaimed, would you like to claim it (Y/n): ", planets[plr->orbit].type == PLANET ? "Planet" : "Starbase");
        prompt(line, usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKCLAIM;
    }
}

void ask_password(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Please enter a new password, or 'none', Sir: ", usn);
        plr->inmode = IN_TEXT;
        plr->cmd = CMD_SETPASSWD;
        plr->maxlen = 9;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void ask_password_again(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Re-enter for verification, or 'none': ", usn);
        plr->inmode = IN_TEXT;
        plr->cmd = CMD_PASSWD2;
        plr->maxlen = 9;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void set_password(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (strlen(plr->input) < 2) {
        sprintf(line, "A planet password must be between 2 and 9 characters, Sir!");
        add_message(line, usn);
    } else if (!sameas(plr->input, queues[usn].passwd)) {
        sprintf(line, "Passwords do not match, Sir!");
        add_message(line, usn);
    } else {
        setmem(planets[plr->orbit].passwd, NAMLEN, 0);
        strcpy(planets[plr->orbit].passwd, plr->input);
        add_message("New password selected, Sir!", usn);
        save_planet(plr->orbit);
    }
}

void ask_tax(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Enter a taxrate to apply to trading: ", usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_SETTAX;
        plr->maxlen = 2;
        plr->limit = 50L;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void set_tax(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if ((long)atoi(plr->input) > plr->limit || atoi(plr->input) < 0) {
        sprintf(line, "Tax rate of %d percent is out of range, Sir!", atoi(plr->input));
        add_message(line, usn);
    } else {
        planets[plr->orbit].tax = atoi(plr->input);
        add_message("Tax rate adjusted, Sir!", usn);
        save_planet(plr->orbit);
    }
}

void ask_transfer(int usn)
{
    int base;
    struct player *plr;
    struct ship *shp;

    plr = &players[usn];
    shp = &ships[usn];
    base = plr->orbit;
    if (plr->inmode == IN_NONE) {
        switch (plr->key) {
        case '1':
            sprintf(line, "Enter number of workers to remove from planet (1-%ld): ", planets[base].workers);
            prompt(line, usn);
            plr->limit = planets[base].workers;
            break;
        case '2':
            sprintf(line, "Enter number of missiles to remove from planet (1-%d): ", planets[base].missiles);
            prompt(line, usn);
            plr->limit = (long)planets[base].missiles;
            break;
        case '3':
            sprintf(line, "Enter number of torpedoes to remove from planet (1-%d): ", planets[base].torps);
            prompt(line, usn);
            plr->limit = (long)planets[base].torps;
            break;
        case '4':
            sprintf(line, "Enter number of decoys to remove from planet (1-%d): ", planets[base].decoys);
            prompt(line, usn);
            plr->limit = (long)planets[base].decoys;
            break;
        case '5':
            sprintf(line, "Enter number of pods to remove from planet (1-%d): ", planets[base].pods);
            prompt(line, usn);
            plr->limit = (long)planets[base].pods;
            break;
        case '6':
            sprintf(line, "Enter number of lasers to remove from planet (1-%d): ", planets[base].lasers);
            prompt(line, usn);
            plr->limit = (long)planets[base].lasers;
            break;
        case 'F':
        case 'f':
            sprintf(line, "Enter number of bombs to remove from planet (1-%d): ", planets[base].bombs);
            prompt(line, usn);
            plr->limit = (long)planets[base].bombs;
            break;
        case 'G':
        case 'g':
            sprintf(line, "Enter number of PDM's to remove from planet (1-%d): ", planets[base].pdms);
            prompt(line, usn);
            plr->limit = (long)planets[base].pdms;
            break;
        case '7':
            prompt("Enter number of workers to add to planet: ", usn);
            plr->limit = (long)classes[shp->class].workers;
            break;
        case '8':
            prompt("Enter number of missiles to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].missiles);
            break;
        case '9':
            prompt("Enter number of torpedoes to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].torps);
            break;
        case '0':
            prompt("Enter number of decoys to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].decoys);
            break;
        case 'D':
        case 'd':
            prompt("Enter number of pods to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].pods);
            break;
        case 'E':
        case 'e':
            prompt("Enter number of lasers to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].lasers);
            break;
        case 'H':
        case 'h':
            prompt("Enter number of bombs to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].bombs);
            break;
        case 'I':
        case 'i':
            prompt("Enter number of PDM's to add to planet: ", usn);
            plr->limit = (long)(32000 - planets[base].pdms);
            break;
        }
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKTRANSFER;
        plr->maxlen = 5;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void transfer(int usn)
{
    int base;
    int amount;
    struct ship *shp;
    struct cargo *crg;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    crg = &cargoes[usn];
    base = plr->orbit;
    amount = atoi(plr->input);
    if (amount > plr->limit || amount < 0) {
        add_message("Transfer value out of range, Sir!", usn);
    } else if (amount == 0) {
        add_message("Transfer ABORTED, Sir!", usn);
    } else {
        switch (plr->orbkey) {
        case '1':
            if (crg->workers + amount > (long)classes[shp->class].workers && classes[shp->class].workers > 0) {
                add_message("Your ship can't lug that many more workers, Sir!", usn);
            } else {
                if (classes[shp->class].workers == 0) {
                    add_message("Your ship is not capable of carrying workers, Sir!", usn);
                } else {
                    planets[base].workers -= (long)amount;
                    crg->workers += (long)amount;
                    show_workers(usn);
                    add_message("Workers removed from planet, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
                dock_menu(usn);
            }
            break;
        case '2':
            if (classes[shp->class].missiles == 0) {
                add_message("Your ship cannot carry missiles, Sir!", usn);
            } else {
                if (shp->missiles + amount > classes[shp->class].missiles) {
                    add_message("Your ship can not carry that many additional missiles, Sir!", usn);
                } else {
                    planets[base].missiles -= amount;
                    shp->missiles += amount;
                    show_missiles(usn);
                    add_message("Missiles removed from planet, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
                dock_menu(usn);
            }
            break;
        case '3':
            if (classes[shp->class].torps == 0) {
                add_message("Your ship cannot carry torpedoes, Sir!", usn);
            } else {
                if (shp->torps + amount > classes[shp->class].torps) {
                    add_message("Your ship can not carry that many additional torpedoes, Sir!", usn);
                } else {
                    planets[base].torps -= amount;
                    shp->torps += amount;
                    show_torpedoes(usn);
                    add_message("Torpedoes removed from planet, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
                dock_menu(usn);
            }
            break;
        case '4':
            if (shp->decoys + amount > classes[shp->class].decoys) {
                add_message("Your ship can not carry that many additional decoys, Sir!", usn);
            } else {
                planets[base].decoys -= amount;
                shp->decoys += amount;
                show_decoys(usn);
                add_message("Decoys removed from planet, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
            }
            dock_menu(usn);
            break;
        case '5':
            if (shp->pods + amount > classes[shp->class].pods) {
                add_message("Your ship can not carry that many additional pods, Sir!", usn);
            } else {
                planets[base].pods -= amount;
                shp->pods += amount;
                show_pods(usn);
                add_message("Pods removed from planet, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
            }
            dock_menu(usn);
            break;
        case '6':
            if (crg->lasers + amount > classes[shp->class].lasers) {
                add_message("Your ship can not carry that many additional lasers, Sir!", usn);
            } else {
                planets[base].lasers -= amount;
                crg->lasers += amount;
                show_lasers(usn);
                add_message("Lasers removed from planet, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
            }
            dock_menu(usn);
            break;
        case '7':
            if (amount <= crg->workers) {
                planets[base].workers += (long)amount;
                crg->workers -= (long)amount;
                show_workers(usn);
                add_message("Workers transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough workers to make the transfer, Sir!", usn);
            }
            break;
        case '8':
            if (shp->missiles >= amount) {
                planets[base].missiles += amount;
                shp->missiles -= amount;
                show_missiles(usn);
                add_message("Missiles transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough missiles to make the transfer, Sir!", usn);
            }
            break;
        case '9':
            if (shp->torps >= amount) {
                planets[base].torps += amount;
                shp->torps -= amount;
                show_torpedoes(usn);
                add_message("Torpedoes transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough torpedoes to make the transfer, Sir!", usn);
            }
            break;
        case '0':
            if (shp->decoys >= amount) {
                planets[base].decoys += amount;
                shp->decoys -= amount;
                show_decoys(usn);
                add_message("Decoys transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough decoys to make the transfer, Sir!", usn);
            }
            break;
        case 'D':
        case 'd':
            if (shp->pods >= amount) {
                planets[base].pods += amount;
                shp->pods -= amount;
                show_pods(usn);
                add_message("Pods transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough pods to make the transfer, Sir!", usn);
            }
            break;
        case 'E':
        case 'e':
            if (crg->lasers >= amount) {
                planets[base].lasers += amount;
                crg->lasers -= amount;
                show_lasers(usn);
                add_message("Lasers transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough lasers to make the transfer, Sir!", usn);
            }
            break;
        case 'F':
        case 'f':
            if (crg->bombs + amount > classes[shp->class].bombs) {
                add_message("Your ship can not carry that many additional bombs, Sir!", usn);
            } else {
                planets[base].bombs -= amount;
                if (planets[base].bombs < 0) {
                    planets[base].bombs = 0;
                }
                crg->bombs += amount;
                show_bombs(usn);
                add_message("Bombs removed from planet, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
            }
            dock_menu(usn);
            break;
        case 'G':
        case 'g':
            if (crg->pdms + amount > classes[shp->class].pdms) {
                add_message("Your ship can not carry that many additional PDM's, Sir!", usn);
            } else {
                planets[base].pdms -= amount;
                crg->pdms += amount;
                show_pdms(usn);
                add_message("PDM's removed from planet, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
            }
            dock_menu(usn);
            break;
        case 'H':
        case 'h':
            if (crg->bombs >= amount) {
                planets[base].bombs += amount;
                if (planets[base].bombs < 0) {
                    planets[base].bombs = 0;
                }
                crg->bombs -= amount;
                show_bombs(usn);
                add_message("Bombs transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough bombs to make the transfer, Sir!", usn);
            }
            break;
        case 'I':
        case 'i':
            if (crg->pdms >= amount) {
                planets[base].pdms += amount;
                crg->pdms -= amount;
                show_pdms(usn);
                add_message("PDM's transfered, Sir!", usn);
                save_planet(plr->orbit);
                save_player(usn);
                dock_menu(usn);
            } else {
                add_message("You don't have enough PDM's to make the transfer, Sir!", usn);
            }
            break;
        default:
            dock_menu(usn);
        }
    }
}

void ask_bank(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Do you wish to (D)eposit or (W)ithdrawl funds: ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKBANK;
    }
}

void choose_bank(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->key == 'D' || plr->key == 'd') {
        queue_command(usn, CMD_ASKDEPOSIT);
    } else if (plr->key == 'W' || plr->key == 'w') {
        queue_command(usn, CMD_ASKWITHDRAW);
    } else {
        queue_command(usn, CMD_ASKBANK);
    }
}

void ask_name(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Please enter a new name (9 chars): ", usn);
        plr->inmode = IN_TEXT;
        plr->cmd = CMD_ASKNAME;
        plr->maxlen = 9;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void set_name(int usn)
{
    struct player *plr;

    plr = &players[usn];
    setmem(&planets[plr->orbit], 10, 0);
    strcpy(planets[plr->orbit].name, plr->input);
    add_message("Congratulations on your new name selection, Sir!", usn);
    save_planet(plr->orbit);
}

void deposit(int usn)
{
    unsigned long amount;
    struct bank *cap;
    struct player *plr;

    plr = &players[usn];
    cap = &banks[usn];
    amount = atol(plr->input);
    if (amount == 0) {
        add_message("Transaction ABORTED, Sir!", usn);
    } else if (amount > 50000000L) {
        add_message("You need to deposit in smaller quantities, Sir!", usn);
    } else if (cap->dolcar < amount) {
        add_message("You don't have enough to cover that deposit, Sir!", usn);
    } else if (planets[plr->orbit].dolcar + amount > 1500000000L) {
        add_message("Sorry, each planetary bank can only keep 1.5 billion dolcar at one time.", usn);
    } else {
        sprintf(line, "You have deposited a total of %ld dolcar, Sir!", amount);
        add_message(line, usn);
        planets[plr->orbit].dolcar += amount;
        cap->dolcar -= amount;
        show_dolcar(usn);
        save_planet(plr->orbit);
        save_player(usn);
    }
}

void withdraw(int usn)
{
    unsigned long amount;
    struct bank *cap;
    struct player *plr;

    plr = &players[usn];
    cap = &banks[usn];
    amount = atol(plr->input);
    if (amount == 0) {
        add_message("Transaction ABORTED, Sir!", usn);
    } else if (amount > 50000000L) {
        add_message("You need to withdrawl in smaller quantities, Sir!", usn);
    } else if (planets[plr->orbit].dolcar < amount) {
        add_message("The planetary bank doesn't have enough to cover your withdrawl, Sir!", usn);
    } else {
        sprintf(line, "You have withdrawn a total of %ld dolcar, Sir!", amount);
        add_message(line, usn);
        planets[plr->orbit].dolcar -= amount;
        cap->dolcar += amount;
        show_dolcar(usn);
        save_planet(plr->orbit);
        save_player(usn);
    }
}

void ask_deposit(int usn)
{
    struct bank *cap;
    struct player *plr;

    plr = &players[usn];
    cap = &banks[usn];
    if (plr->inmode == IN_NONE) {
        sprintf(line, "Deposit how much dolcar into the bank, Sir (You have %ld) ? ", cap->dolcar);
        prompt(line, usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKDEPOSIT;
        plr->maxlen = 8;
        plr->limit = 50000000L;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void ask_withdraw(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        sprintf(line, "Withdrawl how much dolcar from the bank, Sir (%ld available): ", planets[plr->orbit].dolcar);
        prompt(line, usn);
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKWITHDRAW;
        plr->maxlen = 8;
        plr->limit = planets[plr->orbit].dolcar;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void check_password(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (!sameas(planets[plr->orbit].passwd, queues[usn].passwd)) {
        sprintf(line, "Trading privledges denied, Sir! Hope them lasers don't fire!");
        add_message(line, usn);
        plr->flags |= PF_LASERED;
    } else {
        trade_left(usn);
        plr->flags &= ~PF_LASERED;
    }
}

void ask_trade_password(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("You are being hailed to enter a trading password, Sir: ", usn);
        plr->inmode = IN_TEXT;
        plr->cmd = CMD_ASKTRDPASSWD;
        plr->maxlen = 9;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void trade_left(int usn)
{
    clear_window(usn, 0, 1);
    queue_command(usn, CMD_TRADE2);
}

void trade_right(int usn)
{
    clear_window(usn, 1, 1);
    queue_command(usn, CMD_TRADE3);
}

void trade(int usn)
{
    struct player *plr;

    trade_menu(usn);
    plr = &players[usn];
    plr->flags |= PF_TRADING;
    set_keys(usn, KEYS_TRADE);
}

void buy(int usn)
{
    int base;
    int amount;
    struct ship *shp;
    struct cargo *crg;
    struct bank *cap;
    struct player *plr;

    plr = &players[usn];
    shp = &ships[usn];
    crg = &cargoes[usn];
    cap = &banks[usn];
    base = plr->orbit;
    amount = atoi(plr->input);
    if (amount > plr->limit) {
        sprintf(line, "You are asking for more than the %s can supply, Sir!", planets[base].type == PLANET ? "Planet" : "Starbase");
        add_message(line, usn);
    } else if (amount <= 0) {
        add_message("Purchase transaction ABORTED, Sir!", usn);
    } else {
        switch (plr->orbkey) {
        case '1':
            if (classes[shp->class].missiles == 0) {
                add_message("Your ship cannot carry missiles, Sir!", usn);
            } else if (shp->missiles + amount > classes[shp->class].missiles) {
                add_message("Your ship can not carry that many additional missiles, Sir!", usn);
            } else {
                if ((long)amount * (missile_price + tax_on(missile_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (missile_price + tax_on(missile_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].missiles -= amount;
                    }
                    shp->missiles += amount;
                    show_missiles(usn);
                    add_message("You are the proud owner of some missiles, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case '2':
            if (classes[shp->class].torps == 0) {
                add_message("Your ship cannot carry torpedoes, Sir!", usn);
            } else if (shp->torps + amount > classes[shp->class].torps) {
                add_message("Your ship can not carry that many additional torpedoes, Sir!", usn);
            } else {
                if ((long)amount * (torpedo_price + tax_on(torpedo_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (torpedo_price + tax_on(torpedo_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].torps -= amount;
                    }
                    shp->torps += amount;
                    show_torpedoes(usn);
                    add_message("You are the proud owner of some torpedoes, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case '3':
            if (shp->decoys + amount > classes[shp->class].decoys) {
                add_message("Your ship can not carry that many additional decoys, Sir!", usn);
            } else {
                if ((long)amount * (decoy_price + tax_on(decoy_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (decoy_price + tax_on(decoy_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].decoys -= amount;
                    }
                    shp->decoys += amount;
                    show_decoys(usn);
                    add_message("You are the proud owner of some decoys, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case '4':
            if (crg->lasers + amount > classes[shp->class].lasers) {
                add_message("Your ship can not carry that many additional lasers, Sir!", usn);
            } else {
                if ((long)amount * (laser_price + tax_on(laser_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (laser_price + tax_on(laser_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].lasers -= amount;
                    }
                    crg->lasers += amount;
                    show_lasers(usn);
                    add_message("You are the proud owner of some lasers, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case '5':
            if (shp->pods + amount > classes[shp->class].pods) {
                add_message("Your ship can not carry that many additional energy pods, Sir!", usn);
            } else {
                if ((long)amount * (pod_price + tax_on(pod_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (pod_price + tax_on(pod_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].pods -= amount;
                    }
                    shp->pods += amount;
                    show_pods(usn);
                    add_message("You are the proud owner of some energy pods, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case '6':
            if (crg->bombs + amount > classes[shp->class].bombs) {
                add_message("Your ship can not carry that many additional energy bombs, Sir!", usn);
            } else {
                if ((long)amount * (bomb_price + tax_on(bomb_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (bomb_price + tax_on(bomb_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].bombs -= amount;
                        if (planets[base].bombs < 0) {
                            planets[base].bombs = 0;
                        }
                    }
                    crg->bombs += amount;
                    show_bombs(usn);
                    add_message("You are the proud owner of some bombs, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case '7':
            if (crg->pdms + amount > classes[shp->class].pdms) {
                add_message("Your ship can not carry that many additional PDM's, Sir!", usn);
            } else {
                if ((long)amount * (pdm_price + tax_on(pdm_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (pdm_price + tax_on(pdm_price, base));
                    show_dolcar(usn);
                    if (planets[base].type != HOMEBASE) {
                        planets[base].pdms -= amount;
                    }
                    crg->pdms += amount;
                    show_pdms(usn);
                    add_message("You are the proud owner of some PDM's, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        case 'E':
        case 'e':
            if (crg->workers + amount > (long)classes[shp->class].workers && classes[shp->class].workers > 0) {
                add_message("Your ship is luggin' all the workers it can handle, Sir!", usn);
            } else if (classes[shp->class].workers == 0) {
                add_message("Your ship is not capable of carrying workers, Sir!", usn);
            } else {
                if ((long)amount * (worker_price + tax_on(worker_price, base)) > cap->dolcar) {
                    add_message("You can't afford to make the purchase, Sir!", usn);
                } else {
                    cap->dolcar -= (long)amount * (worker_price + tax_on(worker_price, base));
                    show_dolcar(usn);
                    crg->workers += (long)amount;
                    show_workers(usn);
                    add_message("May your new workers serve you well, Sir!", usn);
                    save_planet(plr->orbit);
                    save_player(usn);
                }
            }
            break;
        }
    }
}

void ask_buy(int usn)
{
    int base;
    struct player *plr;

    plr = &players[usn];
    base = plr->orbit;
    if (plr->inmode == IN_NONE) {
        switch (plr->key) {
        case '1':
            sprintf(line, "Enter number of missiles to purchase at %d dolcar each: ", missile_price + tax_on(missile_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].missiles;
            break;
        case '2':
            sprintf(line, "Enter number of torpedoes to purchase at %d dolcar each: ", torpedo_price + tax_on(torpedo_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].torps;
            break;
        case '3':
            sprintf(line, "Enter number of decoys to purchase at %d dolcar each: ", decoy_price + tax_on(decoy_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].decoys;
            break;
        case '4':
            sprintf(line, "Enter number of lasers to purchase at %d dolcar each: ", laser_price + tax_on(laser_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].lasers;
            break;
        case '5':
            sprintf(line, "Enter number of energy pods to purchase at %d dolcar each: ", pod_price + tax_on(pod_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].pods;
            break;
        case '6':
            sprintf(line, "Enter number of bombs to purchase at %d dolcar each: ", bomb_price + tax_on(bomb_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].bombs;
            break;
        case '7':
            sprintf(line, "Enter number of PDM's to purchase at %d dolcar each: ", pdm_price + tax_on(pdm_price, base));
            prompt(line, usn);
            plr->limit = (long)planets[base].pdms;
            break;
        case 'E':
        case 'e':
            sprintf(line, "Enter number of workers to enlist at %d dolcar each: ", worker_price + tax_on(worker_price, base));
            prompt(line, usn);
            plr->limit = 30000;
            break;
        }
        plr->inmode = IN_NUMBER;
        plr->cmd = CMD_ASKBUY;
        plr->maxlen = 5;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void claim_base(int usn)
{
    struct bank *cap;
    struct player *plr;

    plr = &players[usn];
    cap = &banks[usn];
    if (plr->key == 'N' || plr->key == 'n') {
        sprintf(line, "Perhaps some other time in another galaxy!");
        add_message(line, usn);
        set_keys(usn, KEYS_ORBIT);
    } else {
        sprintf(line, "Congratulations on a wise decision, Sir!");
        add_message(line, usn);
        setmem(planets[plr->orbit].owner, 30, 0);
        strcpy(planets[plr->orbit].owner, cap->userid);
        save_planet(plr->orbit);
        dock_left(usn);
    }
}

void shop_left(int usn)
{
    clear_window(usn, 0, 1);
    queue_command(usn, CMD_SHOP2);
}

void shop_right(int usn)
{
    clear_window(usn, 1, 1);
    queue_command(usn, CMD_SHOP3);
}

void shop(int usn)
{
    shop_menu(usn);
    set_keys(usn, KEYS_SHOP);
}

void hire_left(int usn)
{
    clear_window(usn, 0, 1);
    queue_command(usn, CMD_HIRE2);
}

void hire_right(int usn)
{
    clear_window(usn, 1, 1);
    queue_command(usn, CMD_HIRE3);
}

void hire(int usn)
{
    hire_menu(usn);
    set_keys(usn, KEYS_HIRE);
}

void hire_crew(int usn)
{
    struct ship *shp;
    struct bank *cap;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    cap = &banks[usn];
    switch (plr->orbkey) {
    case '1':
        if (shp->crew & CREW_DOCTOR) {
            add_message("You already have a Doctor, Sir!", usn);
            return;
        } else if (!(classes[shp->class].crew & CREW_DOCTOR)) {
            add_message("Your ship class does not support a Doctor, Sir!", usn);
            return;
        } else if (doctor_price > cap->dolcar) {
            add_message("You can't afford to hire a Doctor, Sir!", usn);
            return;
        } else {
            shp->crew |= CREW_DOCTOR;
            cap->dolcar -= (long)doctor_price;
            add_message("May your new Doctor serve you well, Sir!", usn);
            set_color(5, 0);
            put_at(18, 71, ">");
        }
        break;
    case '2':
        if (shp->crew & CREW_GENERAL) {
            add_message("You already have an General, Sir!", usn);
            return;
        } else if (!(classes[shp->class].crew & CREW_GENERAL)) {
            add_message("Your ship class does not support a General, Sir!", usn);
            return;
        } else if (general_price > cap->dolcar) {
            add_message("You can't afford to hire a General, Sir!", usn);
            return;
        } else {
            shp->crew |= CREW_GENERAL;
            cap->dolcar -= (long)general_price;
            add_message("May your new General serve you well, Sir!", usn);
            set_color(5, 0);
            put_at(19, 71, ">");
        }
        break;
    case '3':
        if (shp->crew & CREW_NAV) {
            add_message("You already have a navigation specialist, Sir!", usn);
            return;
        } else if (!(classes[shp->class].crew & CREW_NAV)) {
            add_message("Your ship class does not support a navigation specialist, Sir!", usn);
            return;
        } else if (nav_price > cap->dolcar) {
            add_message("You can't afford to hire a navigational specialist, Sir!", usn);
            return;
        } else {
            shp->crew |= CREW_NAV;
            cap->dolcar -= (long)nav_price;
            add_message("May your new navigation specialist serve you well, Sir!", usn);
            set_color(5, 0);
            put_at(21, 71, ">");
        }
        break;
    case '4':
        if (shp->crew & CREW_COMM) {
            add_message("You already have a communications specialist, Sir!", usn);
            return;
        } else if (!(classes[shp->class].crew & CREW_COMM)) {
            add_message("Your ship class does not support a communications specialist, Sir!", usn);
            return;
        } else if (comm_price > cap->dolcar) {
            add_message("You can't afford to hire a communications specialist, Sir!", usn);
            return;
        } else {
            shp->crew |= CREW_COMM;
            cap->dolcar -= (long)comm_price;
            add_message("May your new communications specialist serve you well, Sir!", usn);
            set_color(5, 0);
            put_at(22, 71, ">");
        }
    }
    show_dolcar(usn);
    save_player(usn);
}

void model_up(int usn)
{
    int class;
    struct player *plr;

    plr = &players[usn];
    class = plr->model;
    put_at(class + 5, 6, "   ");
    if (class == 0) {
        plr->model = 8;
    } else {
        plr->model--;
    }
    update_model(usn);
}

void model_down(int usn)
{
    int class;
    struct player *plr;

    plr = &players[usn];
    class = plr->model;
    put_at(class + 5, 6, "   ");
    if (class == 8) {
        plr->model = 0;
    } else {
        plr->model++;
    }
    update_model(usn);
}

void buy_ship(int usn)
{
    int i;
    int slot;
    struct bank *cap;
    struct player *plr;
    char shpkey[SHKSIZ];

    plr = &players[usn];
    cap = &banks[usn];
    if (cap->dolcar >= classes[plr->model].price) {
        for (i = 0, slot = -1; i < NSHIPS; i++) {
            if (cap->ships[i] == -1) {
                slot = i;
                break;
            }
        }
        if (slot == -1) {
            sprintf(line, "Sorry sir! You are all filled to the brim with ships!");
            add_message(line, usn);
        } else {
            cap->dolcar -= classes[plr->model].price;
            show_dolcar(usn);
            cap->ships[slot] = 1;
            setbtv(bank_file);
            if (obtbtv(&tmp_bank, cap->userid, 0, 5)) {
                updbtv(&banks[usn]);
            }
            sprintf(shpkey, "%s%d", cap->userid, slot);
            setbtv(ship_file);
            if (!obtbtv(&tmp_ship, shpkey, 0, 5)) {
                setmem(&tmp_ship, SHKSIZ, 0);
                strcpy(tmp_ship.key, shpkey);
                tmp_ship.secx = planets[home_base].secx;
                tmp_ship.secy = planets[home_base].secy;
                tmp_ship.ypos = random_to(SECSIZ);
                tmp_ship.xpos = random_to(SECSIZ);
                tmp_ship.class = plr->model;
                tmp_ship.warp = 0;
                tmp_ship.heading = random_to(359);
                tmp_ship.damage = 0;
                tmp_ship.phasers = classes[tmp_ship.class].phasers * 20;
                tmp_ship.flags = 0;
                tmp_ship.flags |= SF_NEW;
                tmp_ship.crew = 0;
                tmp_ship.crew |= CREW_CAPTAIN | CREW_NAV;
                tmp_ship.pods = 2;
                tmp_ship.shields = tmp_ship.spare1 = tmp_ship.spare2 = tmp_ship.torps = 0;
                tmp_ship.missiles = tmp_ship.decoys = tmp_ship.broken = 0;
                tmp_ship.energy = 28000;
                insbtv(&tmp_ship);
            } else {
                catastro("NovaTrek: Duplicate ship! Can't purchase!");
                return;
            }
            setbtv(cargo_file);
            if (!obtbtv(&tmp_cargo, shpkey, 0, 5)) {
                setmem(&tmp_cargo, SHKSIZ, 0);
                strcpy(tmp_cargo.key, shpkey);
                tmp_cargo.workers = tmp_cargo.lasers = tmp_cargo.bombs = tmp_cargo.fuse = 0;
                tmp_cargo.pdms = 0;
                insbtv(&tmp_cargo);
            } else {
                catastro("NovaTrek: Duplicate ship! Can't purchase!");
                return;
            }
            sprintf(line, "You have purchased a new %s! Exit & re-enter the game to use it!", classes[plr->model].name);
            add_message(line, usn);
        }
    } else {
        sprintf(line, "Sir, you cannot afford to purchase a %s!", classes[plr->model].name);
        add_message(line, usn);
    }
}

void ask_hail(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Message: ", usn);
        plr->inmode = IN_TEXT;
        plr->cmd = CMD_HAIL;
        plr->maxlen = 65;
        setmem(plr->input, sizeof(plr->input), 0);
    }
}

void switch_destruct(int usn)
{
    struct ship *shp;
    struct cargo *crg;

    shp = &ships[usn];
    crg = &cargoes[usn];
    if (shp->flags & SF_DESTRUCT) {
        sprintf(line, "WHEW!! Destruction ABORTED!");
        add_message(line, usn);
        shp->flags &= ~SF_DESTRUCT;
    } else {
        shp->flags |= SF_DESTRUCT;
        crg->fuse = 10;
        sprintf(line, "Destruction sequence begun, Sir! You have 50 seconds to abort!");
        add_message(line, usn);
    }
}

void show_help(int usn)
{
    help_screen(usn);
}

void orbit(int usn)
{
    int range;
    long dx;
    long dy;
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    dx = planets[plr->orbit].xpos - shp->xpos;
    dy = shp->ypos - planets[plr->orbit].ypos;
    range = distance(dy, dx, 0);
    if (range > 500) {
        sprintf(line, "Planet %c is still much too far away to orbit with, Sir!", plr->key);
        add_message(line, usn);
    } else {
        sprintf(line, "We are now in orbit with planet %c, Sir!", plr->key);
        add_message(line, usn);
        clear_window(usn, 0, 1);
        orbit_menu(usn);
        plr->flags |= PF_ORBIT;
        plr->flags |= PF_NOENERGY;
        plr->newwarp = shp->warp = 0;
        show_warp(usn);
        set_keys(usn, KEYS_ORBIT);
    }
}

void set_keys(int usn, int mode)
{
    if (mode != -1) {
        players[usn].handler = mode;
    }
    btutrg(channels[usn], 1);
}

int on_scanner(int x, int y)
{
    if (y < 1 || y > 12) {
        return(0);
    }
    if (x < 1 || x > 32) {
        return(0);
    }
    return(1);
}

int in_galaxy(int x, int y)
{
    if (y < 1 || y > 12) {
        return(0);
    }
    if (x < 1 || x > GALWID) {
        return(0);
    }
    return(1);
}

void grow_planet()
{
    int usn;
    long dead;

    for (usn = 0; usn < max_players; usn++) {
        if (can_see(usn, usn) && cargoes[usn].workers > 100L && !(ships[usn].crew & CREW_DOCTOR)) {
            switch (random_to(5)) {
            case 1:
            case 2:
                break;
            case 3:
                dead = cargoes[usn].workers / 10L;
                cargoes[usn].workers -= dead;
                sprintf(line, "Disease has killed %d workers on your ship, Sir!", dead);
                add_message(line, usn);
                show_workers(usn);
                break;
            case 4:
            case 5:
                break;
            }
        }
    }
    if (planets[grow_base].workers > 100L && planets[grow_base].workers < 1000000000L && !sameas(planets[grow_base].owner, "Nobodyown")) {
        planets[grow_base].workers += planets[grow_base].workers / 10L;
        planets[grow_base].dolcar += planets[grow_base].workers / 20L;
        planets[grow_base].missiles += 3;
        planets[grow_base].torps += 5;
        planets[grow_base].decoys += 10;
        planets[grow_base].pods++;
    }
    if (planets[grow_base].type == STARBASE) {
        if (planets[grow_base].shields + 15 <= 100) {
            planets[grow_base].shields += 15;
        } else {
            planets[grow_base].shields = 100;
        }
    }
    planets[grow_base].growing = 0;
    save_planet(grow_base);
    if (num_planets - 1 > grow_base) {
        grow_base++;
        planets[grow_base].growing = 1;
        save_planet(grow_base);
    } else {
        grow_base = 0;
        planets[grow_base].growing = 1;
        save_planet(grow_base);
    }
}

void audit_planet(int number)
{
    int savusr;

    savusr = usrnum;
    usrnum = -1;
    shocst(1, "Working on planet %d, at %d,%d", number, planets[number].secx, planets[number].secy);
    usrnum = savusr;
}

int find_player(int channel)
{
    int i;

    for (i = 0; i < max_players; i++) {
        if (channels[i] == channel) {
            return(i);
        }
    }
    catastro("NovaTrek: Indexing value out of range!");
    return(0);
}

void game_status()
{
    int command;
    char key;
    struct ship *shp;
    struct player *plr;
    int i;

    me = find_player(usrnum);
    if (status == TRIGCH) {
        btutrg(usrnum, 1);
        btuict(usrnum, &key);
        switch (players[me].handler) {
        case KEYS_SHIP:
            command_key(me, key);
            break;
        case KEYS_ORBIT:
            orbit_key(me, key);
            break;
        case KEYS_DOCK:
            dock_key(me, key);
            break;
        case KEYS_TRADE:
            trade_key(me, key);
            break;
        case KEYS_SHOP:
            shop_key(me, key);
            break;
        case KEYS_HIRE:
            hire_key(me, key);
            break;
        }
    } else if (status == CYCLE) {
        read_story(me);
    } else if (status == NEXTCMD) {
        plr = &players[me];
        shp = &ships[me];
        command = plr->cmdq[0];
        if (--plr->ncmds > 0) {
            for (i = 1; i < 10; i++) {
                plr->cmdq[i - 1] = plr->cmdq[i];
            }
        }
        switch (command) {
        case CMD_ASKWARP:
            ask_warp(me);
            break;
        case CMD_ASKTURN:
            ask_heading(me);
            break;
        case CMD_SWSCAN:
            switch_scan(me);
            break;
        case CMD_ASKSCAN:
            ask_scan(me);
            break;
        case CMD_ASKLOCK:
            ask_lock(me);
            break;
        case CMD_ASKPHASER:
            ask_phaser(me);
            break;
        case CMD_ASKMOVE:
            ask_move_planet(me);
            break;
        case CMD_ASKMOVEX:
            ask_move_x(me);
            break;
        case CMD_ASKMOVEY:
            ask_move_y(me);
            break;
        case CMD_SHIELDS:
            switch_shields(me);
            break;
        case CMD_DECOYS:
            fire_decoys(me);
            break;
        case CMD_SCAN:
            clear_window(me, 0, 1);
            scan_labels(me, 0);
            scan_ship(me, 0, plr->scanreq);
            break;
        case CMD_RIGHT:
            if (shp->heading + 2 > 359) {
                shp->heading = 0;
            }
            shp->heading += 2;
            plr->newhead = shp->heading;
            show_heading(me);
            break;
        case CMD_LEFT:
            if (shp->heading - 2 < 0) {
                shp->heading = 359;
            }
            shp->heading -= 2;
            plr->newhead = shp->heading;
            show_heading(me);
            break;
        case CMD_LOCK:
            lock_on(me);
            break;
        case CMD_TURN:
            turn_ship(me);
            break;
        case CMD_SETPHASER:
            set_phaser(me);
            break;
        case CMD_PHASER:
            fire_phaser(me);
            break;
        case CMD_MISSILE:
            fire_missile(me);
            break;
        case CMD_TORPEDO:
            fire_torpedo(me);
            break;
        case CMD_ASKMISSILE:
            ask_missile(me);
            break;
        case CMD_ASKTORPEDO:
            ask_torpedo(me);
            break;
        case CMD_CLOAK:
            switch_cloak(me);
            break;
        case CMD_WARP:
            set_warp(me);
            break;
        case CMD_MOVEPLANET:
            move_planet(me);
            break;
        case CMD_ASKORBIT:
            ask_orbit(me);
            break;
        case CMD_ORBIT:
            orbit(me);
            break;
        case CMD_SCANBASE:
            scan_base(me);
            break;
        case CMD_DOCK:
            if (sameas(planets[plr->orbit].owner, "Nobodyown")) {
                if (count_bases(me) > max_bases) {
                    sprintf(line, "You can't own more than %d planets or starbases, Sir!", max_bases);
                    add_message(line, me);
                } else {
                    ask_claim(me);
                }
            } else if (!is_sysop(me) && !sameas(planets[plr->orbit].owner, usaptr->userid)) {
                sprintf(line, "Sorry Sir, this here establishment don't belong to you, partner!");
                add_message(line, me);
            } else {
                dock_left(me);
                plr->flags &= ~PF_LASERED;
            }
            break;
        case CMD_DOCK2:
            dock_right(me);
            break;
        case CMD_DOCK3:
            dock(me);
            break;
        case CMD_EXIT:
            leave_galaxy(me);
            plr->flags = plr->dspflg = 0;
            shp->flags = 0;
            show_text(NOVAMNU, me);
            usrptr->substt = ST_MENU;
            break;
        case CMD_LEAVEORBIT:
            plr->view = 0;
            plr->flags &= ~(PF_ORBIT | PF_NOENERGY);
            shp->flags |= SF_RELOCK;
            set_keys(me, KEYS_SHIP);
            switch_scan(me);
            break;
        case CMD_ASKPASSWD:
            ask_password(me);
            break;
        case CMD_PASSWD2:
            ask_password_again(me);
            break;
        case CMD_SETPASSWD:
            set_password(me);
            break;
        case CMD_ORBITMENU:
            clear_window(me, 0, 1);
            queue_command(me, CMD_ORBITMENU2);
            break;
        case CMD_ORBITMENU2:
            clear_window(me, 1, 1);
            queue_command(me, CMD_ORBITMENU3);
            break;
        case CMD_ORBITMENU3:
            orbit_menu(me);
            plr->flags |= PF_ORBIT;
            plr->flags &= ~(PF_DOCKED | PF_TRADING);
            set_keys(me, KEYS_ORBIT);
            break;
        case CMD_ASKTAX:
            ask_tax(me);
            break;
        case CMD_SETTAX:
            set_tax(me);
            break;
        case CMD_ASKTRANSFER:
            ask_transfer(me);
            break;
        case CMD_TRANSFER:
            transfer(me);
            break;
        case CMD_ASKBANK:
            ask_bank(me);
            break;
        case CMD_BANK:
            choose_bank(me);
            break;
        case CMD_ASKNAME:
            ask_name(me);
            break;
        case CMD_SETNAME:
            set_name(me);
            break;
        case CMD_DEPOSIT:
            deposit(me);
            break;
        case CMD_WITHDRAW:
            withdraw(me);
            break;
        case CMD_ASKDEPOSIT:
            ask_deposit(me);
            break;
        case CMD_ASKWITHDRAW:
            ask_withdraw(me);
            break;
        case CMD_TRDPASSWD:
            check_password(me);
            break;
        case CMD_TRADE:
            if (sameas(planets[plr->orbit].owner, "Nobodyown")) {
                if (count_bases(me) > max_bases) {
                    sprintf(line, "You can't own more than %d planets or starbases, Sir!", max_bases);
                    add_message(line, me);
                } else {
                    ask_claim(me);
                }
            } else if (!sameas(planets[plr->orbit].passwd, "none") && !is_sysop(me) && !sameas(planets[plr->orbit].owner, usaptr->userid)) {
                ask_trade_password(me);
            } else {
                trade_left(me);
                plr->flags &= ~PF_LASERED;
            }
            break;
        case CMD_TRADE2:
            trade_right(me);
            break;
        case CMD_TRADE3:
            trade(me);
            break;
        case CMD_ASKBUY:
            ask_buy(me);
            break;
        case CMD_BUY:
            buy(me);
            break;
        case CMD_SHOP:
            shop_left(me);
            break;
        case CMD_SHOP2:
            shop_right(me);
            break;
        case CMD_SHOP3:
            shop(me);
            break;
        case CMD_HIRE:
            hire_left(me);
            break;
        case CMD_HIRE2:
            hire_right(me);
            break;
        case CMD_HIRE3:
            hire(me);
            break;
        case CMD_HIRECREW:
            hire_crew(me);
            break;
        case CMD_MODELUP:
            model_up(me);
            break;
        case CMD_MODELDOWN:
            model_down(me);
            break;
        case CMD_BUYSHIP:
            buy_ship(me);
            break;
        case CMD_ASKHAIL:
            ask_hail(me);
            break;
        case CMD_CLAIM:
            claim_base(me);
            break;
        case CMD_DESTRUCT:
            switch_destruct(me);
            break;
        case CMD_HELP:
            if (plr->view == 0) {
                sprintf(line, "Press 'Z', and then '?' to receive help, Sir!");
                add_message(line, me);
            } else {
                clear_window(me, 0, 1);
                queue_command(me, CMD_HELP2);
            }
            break;
        case CMD_HELP2:
            clear_window(me, 1, 1);
            queue_command(me, CMD_HELP3);
            break;
        case CMD_HELP3:
            show_help(me);
            break;
        case CMD_USERS:
            if (plr->view == 0) {
                sprintf(line, "Press 'Z', and then 'U' to get a user listing, Sir!");
                add_message(line, me);
            } else {
                clear_window(me, 0, 1);
                queue_command(me, CMD_USERS2);
            }
            break;
        case CMD_USERS2:
            list_players(me);
            break;
        case CMD_REDRAW:
            redraw_scan(me);
            break;
        case CMD_DIE:
            players[me].flags &= ~PF_INGAME;
            if (count_bases(me)) {
                abandon_bases(me);
                queue_command(me, CMD_DIE);
            } else {
                hit_ship(me, 50, me);
            }
            break;
        case CMD_ATTACK:
            attack_base(me);
            break;
        case CMD_ASKPASS:
            ask_pass(me);
            break;
        case CMD_ASKPASS2:
            ask_pass_password(me);
            break;
        case CMD_PASS:
            grant_pass(me);
            break;
        }
    } else {
        dfsthn();
    }
}

void redraw_scan(int usn)
{
    struct ship *shp;
    struct player *plr;

    shp = &ships[usn];
    plr = &players[usn];
    if (plr->view == 1) {
        clear_screen(usn);
        show_text(GALWAR, usn);
        draw_sector(usn);
        if (plr->lock != -1) {
            scan_labels(usn, 1);
        }
    } else if (plr->view == 0) {
        clear_screen(usn);
        draw_galaxy(usn);
        prompt("", usn);
        shp->flags |= SF_RELOCK;
    }
}

void abandon_bases(int usn)
{
    int i;

    for (i = 0; i < num_planets; i++) {
        if (sameas(planets[i].owner, banks[usn].userid)) {
            setmem(&planets[i], 30, 0);
            setmem(planets[i].owner, 30, 0);
            setmem(planets[i].passwd, NAMLEN, 0);
            strcpy(planets[i].name, "Unwanted ");
            strcpy(planets[i].owner, "Nobodyown");
            strcpy(planets[i].passwd, "none");
            planets[i].type = random_to(2);
            planets[i].type--;
            if (planets[i].type == STARBASE) {
                planets[i].pods = random_to(5);
                planets[i].missiles = random_to(5);
                planets[i].torps = random_to(5);
                planets[i].decoys = random_to(5);
                planets[i].workers = (long)random_to(3500);
            } else {
                planets[i].workers = (long)random_to(1500);
                save_planet(i);
            }
        }
    }
}

void ask_pass(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        prompt("Enter planet to request trading pass for: ", usn);
        plr->inmode = IN_TARGET;
        plr->cmd = CMD_ASKPASS;
    }
}

void ask_pass_password(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (plr->inmode == IN_NONE) {
        if (planets[plr->orbit].type == STARBASE && planets[plr->orbit].shields > 0 && planets[plr->orbit].down == 0) {
            prompt("You are being hailed to enter a trading password, Sir: ", usn);
            plr->inmode = IN_TEXT;
            plr->cmd = CMD_ASKPASS;
            plr->maxlen = 9;
            setmem(plr->input, sizeof(plr->input), 0);
        } else {
            sprintf(line, "There is no need to gain a pass for base %d, Sir!", plr->orbslot + 1);
            add_message(line, usn);
        }
    }
}

void grant_pass(int usn)
{
    struct player *plr;

    plr = &players[usn];
    if (!sameas(planets[plr->orbit].passwd, queues[usn].passwd)) {
        sprintf(line, "Pass declined, Sir!");
    } else {
        plr->hits[plr->orbslot] = 1;
        sprintf(line, "You are cleared to trade with base %d, Sir!", plr->orbslot + 1);
    }
    add_message(line, usn);
}

void switch_base_shields(int usn)
{
    struct player *plr;

    plr = &players[usn];
    planets[plr->orbit].down ^= 0x1;
    save_planet(plr->orbit);
    sprintf(line, "Starbase shields are now %s, Sir!", planets[plr->orbit].down == 0 ? "UP *ACTIVE*" : "DOWN *INACTIVE*");
    add_message(line, usn);
}

void attack_base(int usn)
{
    struct player *plr;
    struct cargo *crg;

    plr = &players[usn];
    crg = &cargoes[usn];
    if (crg->bombs == 0) {
        sprintf(line, "You see bombs I don't see, Sir?");
        add_message(line, usn);
    } else if (crg->bombs >= planets[plr->orbit].pdms) {
        sprintf(line, "You have seized the %s, Sir!  Congratulations!", planets[plr->orbit].type != PLANET ? "Starbase" : "Planet");
        add_message(line, usn);
        crg->bombs -= planets[plr->orbit].pdms;
        show_bombs(usn);
        planets[plr->orbit].pdms = 0;
        setmem(planets[plr->orbit].owner, 30, 0);
        strcpy(planets[plr->orbit].owner, banks[usn].userid);
        save_planet(plr->orbit);
    } else {
        sprintf(line, "You have destroyed %d PDM's on the %s surface, Sir!", crg->bombs, planets[plr->orbit].type != PLANET ? "Starbase" : "Planet");
        add_message(line, usn);
        planets[plr->orbit].pdms -= crg->bombs;
        if (planets[plr->orbit].pdms < 0) {
            planets[plr->orbit].pdms = 0;
        }
        save_planet(plr->orbit);
        crg->bombs = 0;
        show_bombs(usn);
        plr->flags |= PF_LASERED;
        plr->hits[plr->orbslot] = 0;
    }
}

void seat_player()
{
    int i;

    for (i = 0; i < max_players; i++) {
        if (channels[i] == -1) {
            channels[i] = usrnum;
            num_players++;
            me = i;
            return;
        }
    }
}

int first_ship()
{
    int i;

    for (i = 0; i < NSHIPS; i++) {
        if (banks[me].ships[i] != -1) {
            return(i);
        }
    }
    return(-1);
}

int count_bases(int usn)
{
    int i;
    int count;

    for (i = 0, count = 0; i < num_planets; i++) {
        if (sameas(planets[i].owner, uacoff(channels[usn]))) {
            count++;
        }
    }
    return(count);
}

void close_ranks()
{
    int i;

    for (i = 0; i < 5; i++) {
        if (wait_queue[i] == -1) {
            if (wait_queue[i + 1] == -1) {
                return;
            }
            wait_queue[i] = wait_queue[i + 1];
            wait_queue[i + 1] = -1;
        }
    }
}

int queue_length()
{
    int i;

    close_ranks();
    for (i = 0; i < 6; i++) {
        if (wait_queue[i] == -1) {
            return(i);
        }
    }
    return(6);
}

void call_waiting()
{
    int i;

    if (queue_length() + num_players < max_players) {
        for (i = 0; i < 6; i++) {
            if (wait_queue[i] != -1) {
                setmbk(catalog);
                prfmsg(GALSTPG);
                othusn = wait_queue[i];
                injoth();
                wait_queue[i] = -1;
            }
            if (wait_ticks[i] != -1) {
                wait_ticks[i] = -1;
            }
        }
    }
}

void leave_queue(int channel)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (wait_queue[i] == channel) {
            wait_queue[i] = -1;
            wait_ticks[i] = -1;
            close_ranks();
            return;
        }
    }
}

void page_waiting(int place)
{
    int last;

    last = queue_length() - 1;
    if (wait_queue[place] == -1) {
        wait_ticks[place] = -1;
        close_ranks();
    } else if (user[wait_queue[place]].flags & NOINJO) {
        wait_queue[last] = wait_queue[place];
        wait_ticks[last] = -1;
        wait_queue[place] = -1;
        wait_ticks[place] = -1;
        close_ranks();
    } else {
        setmbk(catalog);
        prfmsg(GALSTPG);
        othusn = wait_queue[place];
        injoth();
    }
}

void show_queue()
{
    int i;

    if (queue_length() > 0) {
        prf("\rThere are %d users on the waiting list\r", queue_length());
        prf("--------------------------------------\r");
        for (i = 0; i < 6; i++) {
            if (wait_queue[i] != -1) {
                prf("# %-2d      %-30s      %s\r", i + 1, uacoff(wait_queue[i]), wait_ticks[i] > 0 ? "(Paged)" : "(Waiting)");
            }
        }
        prf("\r");
        outprf(usrnum);
    }
}

int our_state()
{
    return(our_number);
}

#include "license.h"
