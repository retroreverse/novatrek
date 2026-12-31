/*
 *   NOVATREK.H
 *
 *   NovaTrek for The Major BBS: records, globals and routines shared by the
 *   source files of DPINOVA.DLL.
 */

#define SHKSIZ      34              /* User-ID + ship number                 */
#define NCLASS      14              /* classes: ships, synthoids and weapons */
#define NSHIPS      20              /* ships that one captain can own        */
#define NQUEUE      7               /* waiting-list slots                    */
#define NBASES      4               /* planets/starbases seen in one sector  */
#define NCMDS       10              /* commands a captain can have queued    */
#define NMSGS       16              /* messages waiting for one captain      */
#define MSGLEN      80
#define NAMLEN      10              /* planet names and passwords            */
#define NWEAPON     30              /* weapons and decoys under way          */

#define ESC         27
#define MAXWPN      15              /* missiles and torpedoes; decoys, too   */

#define GALWID      38              /* sectors across the galaxy             */
#define GALHGT      12              /* sectors down                          */
#define SECSIZ      10000           /* size of a sector, both ways           */
#define SQRWID      312             /* a sector scan has 32 squares across   */
#define SQRHGT      833             /*    and 12 down                        */

#define TRIGCH      4               /* status: trigger character received    */
#define NEXTCMD     220             /* status: run the next queued command   */

/* usrptr->substt */

#define ST_ENTER        0       /* coming in, or waiting for a seat       */
#define ST_MENU         1       /* main menu                              */
#define ST_PLAY         2       /* in the game                            */
#define ST_RETURN       3       /* any key: back to the menu              */
#define ST_PICK         4       /* picking a ship                         */
#define ST_STORY        5       /* reading the story                      */
#define ST_PAUSED       6       /* the story waits for a key              */
#define ST_NEWCAP       7       /* a new captain has read the welcome     */

/* player.handler: who gets the keys */

#define KEYS_SHIP       1
#define KEYS_ORBIT      2
#define KEYS_DOCK       3
#define KEYS_TRADE      4
#define KEYS_SHOP       5
#define KEYS_HIRE       6

/* player.inmode: what is being typed */

#define IN_NONE         0       /* single keys                            */
#define IN_NUMBER       1       /* a number                               */
#define IN_TARGET       2       /* the letter of a ship                   */
#define IN_TEXT         3       /* a line of text                         */

/* ship.class; lower classes are those of the captains */

#define CLS_RAIDER      9       /* synthoid that attacks on sight         */
#define CLS_ROAMER      10      /* synthoid that attacks once it was hit  */
#define CLS_MISSILE     11
#define CLS_TORPEDO     12
#define CLS_DECOY       13

/* planet.type */

#define PLANET          0
#define STARBASE        1
#define HOMEBASE        2       /* Galactica: ship yard and hiring hall   */

/* ship.flags */

#define SF_NEW          0x01    /* set when the ship is made              */
#define SF_RIGHT        0x02    /* which window has the scan of the target */
#define SF_RELOCK       0x04    /* show the name of the target again      */
#define SF_SHIELDS      0x08    /* shields are up                         */
#define SF_CLOAK        0x10    /* cloaking device is on                  */
#define SF_CLKCHG       0x20    /* cloak was switched, tell the others    */
#define SF_ANGRY        0x40    /* synthoid was hit                       */
#define SF_DESTRUCT     0x80    /* self-destruct is running               */

/* ship.crew and shpcls.crew */

#define CREW_CAPTAIN    0x01
#define CREW_DOCTOR     0x02
#define CREW_COMM       0x04    /* communications specialist              */
#define CREW_GENERAL    0x08    /* defense specialist                     */
#define CREW_NAV        0x10    /* navigation specialist                  */
#define CREW_ALL        0xff

/* ship.broken and player.dspflg */

#define BROKEN_SHIELDS  0x01
#define DF_LOCKED       0x01    /* the scan window shows another target   */

/* player.flags */

#define PF_INGAME       0x02
#define PF_ORBIT        0x04
#define PF_DOCKED       0x08
#define PF_NOENERGY     0x10    /* the energy display is covered          */
#define PF_TRADING      0x20
#define PF_NOPANEL      0x40    /* the panel is covered                   */
#define PF_LASERED      0x80    /* planet lasers fire at the ship         */

/* Commands: player.cmdq[] and, while something is typed, player.cmd */

#define CMD_WARP        0
#define CMD_TURN        1
#define CMD_ASKWARP     2       /* ASK...: prompt for it                  */
#define CMD_ASKTURN     3
#define CMD_SWSCAN      4
#define CMD_ASKSCAN     5
#define CMD_SCAN        6
#define CMD_ASKLOCK     7
#define CMD_LOCK        8
#define CMD_SETPHASER   9
#define CMD_ASKPHASER   10
#define CMD_PHASER      11
#define CMD_SHIELDS     12
#define CMD_ASKHAIL     13
#define CMD_CLOAK       14
#define CMD_HAIL        15
#define CMD_RIGHT       16
#define CMD_LEFT        17
#define CMD_ASKMISSILE  18
#define CMD_ASKTORPEDO  19
#define CMD_MISSILE     20
#define CMD_TORPEDO     21
#define CMD_DECOYS      22
#define CMD_ASKMOVE     23
#define CMD_ASKMOVEX    24
#define CMD_ASKMOVEY    25
#define CMD_MOVEPLANET  26
#define CMD_ASKORBIT    27
#define CMD_ORBIT       28
#define CMD_SCANBASE    29
#define CMD_EXIT        30
#define CMD_DOCK        31
#define CMD_DOCK2       32
#define CMD_DOCK3       33
#define CMD_LEAVEORBIT  34
#define CMD_SETPASSWD   35
#define CMD_ASKPASSWD   36
#define CMD_PASSWD2     37
#define CMD_ORBITMENU   38      /* 2, 3: next steps of a redraw           */
#define CMD_ORBITMENU2  39
#define CMD_ORBITMENU3  40
#define CMD_ASKTAX      41
#define CMD_SETTAX      42
#define CMD_ASKTRANSFER 43
#define CMD_TRANSFER    44
#define CMD_ASKBANK     45
#define CMD_BANK        46
#define CMD_ASKDEPOSIT  47
#define CMD_ASKWITHDRAW 48
#define CMD_DEPOSIT     49
#define CMD_WITHDRAW    50
#define CMD_ASKBUY      53
#define CMD_BUY         54
#define CMD_ASKTRDPASSWD 55
#define CMD_TRDPASSWD   56
#define CMD_TRADE       57
#define CMD_TRADE2      58
#define CMD_TRADE3      59
#define CMD_SHOP        60
#define CMD_SHOP2       61
#define CMD_SHOP3       62
#define CMD_MODELUP     63
#define CMD_MODELDOWN   64
#define CMD_BUYSHIP     65
#define CMD_HIRE        66
#define CMD_HIRE2       67
#define CMD_HIRE3       68
#define CMD_HIRECREW    69
#define CMD_ASKCLAIM    70
#define CMD_CLAIM       71
#define CMD_DESTRUCT    72
#define CMD_HELP        73
#define CMD_HELP2       74
#define CMD_HELP3       75
#define CMD_USERS       76
#define CMD_USERS2      77
#define CMD_ASKNAME     78
#define CMD_SETNAME     79
#define CMD_REDRAW      81
#define CMD_DIE         82      /* give up                                */
#define CMD_ASKPASS     83
#define CMD_ASKPASS2    84
#define CMD_PASS        85
#define CMD_ATTACK      86

struct shpcls {                     /* ship class, from DPINOVA.MSG          */
     char name[12];  /* +0x00 model name */
     long price;  /* +0x0C shipyard purchase price */
     int shields;                   /* most shields                          */
     int phasers;                   /* phaser strength                       */
     int cloak;                     /* 1=has a cloaking device               */
     int damage;                    /* damage control                        */
     int warp;                      /* top speed                             */
     int missiles;  /* +0x1A missile inventory */
     int torps;  /* +0x1C torpedoes in stock */
     int decoys;  /* +0x1E decoy inventory */
     int workers;  /* +0x20 available workforce */
     int lasers;  /* +0x22 laser inventory */
     int bombs;  /* +0x24 bomb inventory */
     int accel;                     /* acceleration                          */
     int tract;                     /* tractor strength                      */
     int pods;  /* +0x2A energy pods */
     int pdms;                      /* planetary defence missiles            */
     int crew;                      /* crew bits, as in struct ship          */
};

#ifdef GCWINNT
typedef short BTVINT;
#define USR(n)           (usroff(n))
#define USRCLS(n)        (usroff(n)->usrcls)
#pragma pack(push, 1)
#else
typedef int BTVINT;
#define USR(n)           (&user[n])
#define USRCLS(n)        (user[n].class)
#endif

struct ship {                       /* DPINOVA1.DAT                          */
     char key[SHKSIZ];  /* +0x00 account name and ship number */
     BTVINT heading;  /* +0x22 course in degrees */
     BTVINT class;  /* +0x24 ship class index */
     BTVINT shields;  /* +0x26 shield strength */
     BTVINT spare1;  /* +0x28 reserved for record layout */
     BTVINT spare2;  /* +0x2A reserved for record layout */
     BTVINT phasers;                   /* phaser charge                         */
     BTVINT damage;  /* +0x2E damage sustained */
     BTVINT warp;  /* +0x30 warp speed */
     BTVINT torps;  /* +0x32 torpedoes in stock */
     BTVINT missiles;  /* +0x34 missile inventory */
     BTVINT decoys;  /* +0x36 decoy inventory */
     BTVINT flags;  /* +0x38 status bits */
     BTVINT secx;                      /* sector                                */
     BTVINT secy;  /* +0x3C sector row */
     BTVINT ypos;                      /* position in the sector                */
     BTVINT xpos;  /* +0x40 horizontal position within the sector */
     BTVINT broken;                    /* 1=shields out of order                */
     BTVINT crew;  /* +0x44 specialist flags */
     BTVINT energy;  /* +0x46 remaining energy */
     BTVINT pods;                      /* energy pods                           */
};

struct cargo {                      /* DPINOVA2.DAT                          */
     char key[SHKSIZ];  /* +0x00 account name and ship number */
     long workers;  /* +0x22 available workforce */
     BTVINT lasers;  /* +0x26 laser inventory */
     BTVINT bombs;  /* +0x28 bomb inventory */
     BTVINT focus;                     /* phaser focus                          */
     BTVINT fuse;                      /* self-destruct countdown               */
     BTVINT pdms;  /* +0x2E planetary defense missiles */
     BTVINT spare;  /* +0x30 reserved for record layout */
};

struct bank {                       /* DPINOVA3.DAT                          */
     char userid[30];  /* +0x00 BBS account name */
     long score;  /* +0x1E points earned */
     unsigned long dolcar;  /* +0x22 available funds */
     BTVINT ships[NSHIPS];             /* class of each ship, -1=none           */
};

struct planet {                     /* DPINOVA4.DAT                          */
     char name[NAMLEN];  /* +0x00 display name */
     char owner[30];  /* +0x0A owner identifier */
     char passwd[NAMLEN];  /* +0x28 access password */
     unsigned long dolcar;  /* +0x32 available funds */
     unsigned long workers;  /* +0x36 available workforce */
     BTVINT number;  /* +0x3A record number */
     BTVINT lasers;  /* +0x3C laser inventory */
     BTVINT missiles;  /* +0x3E missile inventory */
     BTVINT torps;  /* +0x40 torpedoes in stock */
     BTVINT decoys;  /* +0x42 decoy inventory */
     BTVINT secx;  /* +0x44 sector column */
     BTVINT secy;  /* +0x46 sector row */
     BTVINT ypos;  /* +0x48 vertical position within the sector */
     BTVINT xpos;  /* +0x4A horizontal position within the sector */
     BTVINT spare1;  /* +0x4C reserved for record layout */
     BTVINT tax;  /* +0x4E local tax rate */
     BTVINT shields;  /* +0x50 shield strength */
     BTVINT type;                      /* 0=planet 1=starbase 2=home base       */
     BTVINT pods;  /* +0x54 energy pods */
     BTVINT growing;  /* +0x56 growth status */
     BTVINT down;                      /* 1=shields are down                    */
     BTVINT pdms;  /* +0x5A planetary defense missiles */
     BTVINT bombs;  /* +0x5C bomb inventory */
     BTVINT spare2;  /* +0x5E reserved for record layout */
};

#ifdef GCWINNT
#pragma pack(pop)
DFAFILE *opnbtv(char *fn, int sz);
void setbtv(DFAFILE *fp);
void clsbtv(DFAFILE *fp);
void insbtv(void *buf);
void updbtv(void *buf);
void delbtv(void);
long absbtv(void);
void gabbtv(void *buf, long pos, int key);
int obtbtv(void *recptr, void *key, int keynum, int obtopt);
int qnpbtv(int getopt);
#endif

struct player {                     /* what each captain is doing            */
     char input[68];                /* text typed at the prompt              */
     char dmgtxt[10];  /* +0x44 damage description */
     char key;  /* +0x4E flight command key */
     char orbkey;  /* +0x4F orbit command key */
     unsigned long limit;           /* largest amount that can be entered    */
     int timers[10];  /* +0x54 action countdowns */
     int bases[6];                  /* planets in this sector                */
     int cmdq[12];                  /* queued commands                       */
     int hits[6];                   /* shields hit already                   */
     int inmode;  /* +0x98 expected input format */
     int cmd;  /* +0x9A pending command */
     int maxlen;  /* +0x9C input length limit */
     int newwarp;  /* +0x9E requested speed */
     int accel;  /* +0xA0 change in speed per tick */
     int newhead;  /* +0xA2 requested course */
     int scanx;  /* +0xA4 scanner column */
     int scany;  /* +0xA6 scanner row */
     int view;  /* +0xA8 scanner mode */
     int lockreq;  /* +0xAA pending lock request */
     int scanreq;  /* +0xAC pending scan request */
     int lock;                      /* ship that is locked on, -1=none       */
     int target;  /* +0xB0 selected target */
     int trackee;  /* +0xB2 contact being followed */
     int owner;                     /* who launched this weapon              */
     int chgpln;  /* +0xB6 planet selected for relocation */
     int chgx;  /* +0xB8 destination column */
     int chgy;  /* +0xBA destination row */
     int orbit;  /* +0xBC orbital target */
     int orbslot;  /* +0xBE orbital position */
     int flags;  /* +0xC0 status bits */
     int model;                     /* class on show at the ship yard        */
     int spare;  /* +0xC4 reserved for record layout */
     int shipno;  /* +0xC6 ship number within the account */
     int overlap;  /* +0xC8 overlapping contacts */
     int ncmds;  /* +0xCA commands waiting to run */
     int nlines;  /* +0xCC lines waiting to display */
     int handler;  /* +0xCE active keyboard mode */
     int panel;  /* +0xD0 selected instrument panel */
     int lastmsg;  /* +0xD2 last message index */
     int dspflg;  /* +0xD4 display flags */
     FILE *story;  /* +0xD6 open story file */
};

struct msgque {                     /* messages waiting for a captain        */
     char msg[NMSGS][MSGLEN];  /* +0x00 queued message text */
     char prompt[MSGLEN];  /* +0x500 input prompt */
     char passwd[NAMLEN];  /* +0x550 access password */
     int next;  /* +0x55A next entry index */
     int count;  /* +0x55C number of entries */
};

int valid_code(char *text);

#ifdef GCWINNT
void EXPORT init__dpinova(void);
#else
void init__dpinova(void);
#endif
void hangup(void);
void leave_galaxy(int usn);
void shutdown_game(void);
int game_input(void);
int main_menu(void);
void pick_ship(void);
void new_ship(int usn, int class, char *shpkey);
int list_bases(int usn);
void enter_game(int usn);
int random_to(int limit);
long random_long(unsigned long limit);
void prompt(char *text, int usn);
void add_message(char *text, int usn);
void put_at(int row, int col, char *text);
void set_color(int fore, int back);
void blank_field(int row, int col, int back, int width);
void draw_galaxy(int usn);
void broadcast(char *text, int usn);
int command_key();
int orbit_key();
int dock_key();
int trade_key();
int shop_key();
int hire_key();
void tell_sector(char *text, int usn);
void show_sector(int usn, int view, int except);
int weapons_out(int usn);
int decoys_out(int usn);
void draw_sector(int usn);
void number_key(int usn);
void text_key(int usn);
void target_key(int usn);
void slow_tick(void);
void lose_lock(int weapon, int target);
void warp_tick(void);
void move_ships(void);
void move_weapons(void);
void move_ship(int usn);
void change_sector(int oldx, int oldy, int newx, int newy, int usn);
void cloak_sector(int oldx, int oldy, int newx, int newy, int usn);
void erase_sector(int usn);
void show_arrivals(int usn);
void plot_ship(int usn);
int square_taken(int usn, int x, int y);
int sector_taken(int usn, int x, int y);
void home_cursors(int usn, int view);
void home_cursor(int usn);
void echo_key(int usn, char key, int back);
void hit_ship(int attacker, int points, int usn);
void check_ship(int attacker, int usn);
void orbit_menu(int usn);
void dock_menu(int usn);
void help_screen(int usn);
void trade_menu(int usn);
void shop_menu(int usn);
void list_players(int usn);
void hire_menu(int usn);
void show_model(int usn);
void update_model(int usn);
void show_panel(int usn);
void show_base(int usn, int range, int angle, int bearing);
int bearing_to(int heading, int angle);
void name_damage(int usn, int target);
void destroy_ship(int attacker, int usn);
void clear_screen(int usn);
int distance(long dy, long dx, int angle);
int can_see(int usn, int target);
void combat_tick(void);
void synthoid_tick(int synth, int target, int angle, int range);
void weapon_tick(int weapon, int target, int angle, int range);
void decoy_tick(int decoy, int target, int angle, int range);
int count_players(int usn);
void new_synthoid(int usn);
void launch_weapon(int usn, int class, int target, int angle);
void launch_decoy(int usn, int target, int angle);
void remove_weapon(int weapon);
void remove_decoy(int decoy);
void free_player(int usn);
int is_synthoid(int usn);
int is_weapon(int usn);
int is_docked(int usn);
int base_at(int usn, int key);
void queue_command(int usn, int command);
void save_planet(int number);
void save_player(int usn);
int is_sysop(int usn);
void show_text(int msgnum, int usn);
void beep(int usn);
int tax_on(int price, int base);
int is_cloaked(int usn);
int is_hidden(int usn);
void announce(int usn);
int use_energy(int usn, int amount, int warn);
void stop_ship(int usn);
void open_pod(int usn, int amount);
void flush_text(int usn);
void destruct_tick(int usn);
void raw_output(int usn);
void restore_output(int channel);
void show_story(int usn);
void manual_done(int aborted);
void read_story(int usn);
void close_story(int usn);
void ask_warp(int usn);
void ask_heading(int usn);
void switch_scan(int usn);
void ask_scan(int usn);
void ask_lock(int usn);
void ask_phaser(int usn);
void ask_move_planet(int usn);
void ask_move_x(int usn);
void ask_move_y(int usn);
void switch_shields(int usn);
void fire_decoys(int usn);
void clear_window(int usn, int side, int full);
void scan_labels(int usn, int side);
void scan_ship(int usn, int side, int target);
void show_heading(int usn);
void show_shields(int usn, int percent);
void show_phasers(int usn);
void show_warp(int usn);
void show_energy(int usn);
void show_position(int usn);
void show_cloak(int usn);
void show_damage(int usn, int target);
void show_dolcar(int usn);
void show_torpedoes(int usn);
void show_missiles(int usn);
void show_decoys(int usn);
void show_workers(int usn);
void show_lasers(int usn);
void show_bombs(int usn);
void show_pdms(int usn);
void show_pods(int usn);
void lock_on(int usn);
void turn_ship(int usn);
void set_phaser(int usn);
void fire_missile(int usn);
void fire_torpedo(int usn);
void fire_phaser(int usn);
void ask_missile(int usn);
void ask_torpedo(int usn);
void switch_cloak(int usn);
void set_warp(int usn);
void move_planet(int usn);
void ask_orbit(int usn);
void scan_base(int usn);
void dock_left(int usn);
void dock_right(int usn);
void dock(int usn);
void ask_claim(int usn);
void ask_password(int usn);
void ask_password_again(int usn);
void set_password(int usn);
void ask_tax(int usn);
void set_tax(int usn);
void ask_transfer(int usn);
void transfer(int usn);
void ask_bank(int usn);
void choose_bank(int usn);
void ask_name(int usn);
void set_name(int usn);
void deposit(int usn);
void withdraw(int usn);
void ask_deposit(int usn);
void ask_withdraw(int usn);
void check_password(int usn);
void ask_trade_password(int usn);
void trade_left(int usn);
void trade_right(int usn);
void trade(int usn);
void buy(int usn);
void ask_buy(int usn);
void claim_base(int usn);
void shop_left(int usn);
void shop_right(int usn);
void shop(int usn);
void hire_left(int usn);
void hire_right(int usn);
void hire(int usn);
void hire_crew(int usn);
void model_up(int usn);
void model_down(int usn);
void buy_ship(int usn);
void ask_hail(int usn);
void switch_destruct(int usn);
void show_help(int usn);
void orbit(int usn);
void set_keys(int usn, int mode);
int on_scanner(int x, int y);
int in_galaxy(int x, int y);
void grow_planet(void);
void audit_planet(int number);
int find_player(int channel);
void game_status(void);
void redraw_scan(int usn);
void abandon_bases(int usn);
void ask_pass(int usn);
void ask_pass_password(int usn);
void grant_pass(int usn);
void switch_base_shields(int usn);
void attack_base(int usn);
void seat_player(void);
int first_ship(void);
int count_bases(int usn);
void close_ranks(void);
int queue_length(void);
void call_waiting(void);
void leave_queue(int channel);
void page_waiting(int place);
void show_queue(void);
int our_state(void);
