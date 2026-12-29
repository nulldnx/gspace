#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    uint8_t r, g, b;
} Color;

typedef struct {
    char ch;
    uint8_t r, g, b;
    bool bold;
} Cell;

/* Paleta Gruvbox Material Dark */
static const Color BG     = { 0x28, 0x28, 0x28 }; /* #282828 */
static const Color DARK   = { 0x50, 0x49, 0x45 }; /* #504945 */
static const Color GRAY   = { 0x92, 0x83, 0x74 }; /* #928374 */
static const Color SAND   = { 0xA8, 0x99, 0x84 }; /* #a89984 */
static const Color CREAM  = { 0xEB, 0xDB, 0xB2 }; /* #ebdbb2 */
static const Color AQUA   = { 0x89, 0xB4, 0x82 }; /* #89b482 */
static const Color GREEN  = { 0xA9, 0xB6, 0x65 }; /* #a9b665 */
static const Color BLUE   = { 0x7D, 0xAE, 0xA3 }; /* #7daea3 */
static const Color YELLOW = { 0xD8, 0xA6, 0x57 }; /* #d8a657 */
static const Color ORANGE = { 0xE7, 0x8A, 0x4E }; /* #e78a4e */
static const Color RED    = { 0xEA, 0x69, 0x62 }; /* #ea6962 */
static const Color PURPLE = { 0xD3, 0x86, 0x9B }; /* #d3869b */

static const Color ACCENTS[] = {
    { 0xEB, 0xDB, 0xB2 }, /* cream */
    { 0xD8, 0xA6, 0x57 }, /* yellow */
    { 0xE7, 0x8A, 0x4E }, /* orange */
    { 0xEA, 0x69, 0x62 }, /* red */
    { 0xD3, 0x86, 0x9B }, /* purple */
    { 0x7D, 0xAE, 0xA3 }, /* blue */
    { 0x89, 0xB4, 0x82 }, /* aqua */
    { 0xA9, 0xB6, 0x65 }, /* green */
};
static const int NUM_ACCENTS = (int)(sizeof(ACCENTS) / sizeof(ACCENTS[0]));

typedef struct {
    int h;
    int w;
    const char *lines[7];
    Color primary;
    Color accent;
    Color ring;
} PlanetSprite;

static const PlanetSprite PLANET_SPRITES[] = {
    /* 0: Saturno con anillos */
    {
        5, 19,
        {
            "      .-----.      ",
            "  ___/  ~~~  \\___  ",
            " (===|  ===  |===) ",
            "  ```\\  ~~~  /```  ",
            "      '-----'      "
        },
        { 0xD8, 0xA6, 0x57 }, /* yellow */
        { 0xE7, 0x8A, 0x4E }, /* orange */
        { 0xEB, 0xDB, 0xB2 }  /* cream */
    },
    /* 1: Planeta rocoso con cráteres */
    {
        5, 11,
        {
            "   .---.   ",
            " .' o   '. ",
            " |   O  o| ",
            " '.  o  .' ",
            "   '---'   "
        },
        { 0xEA, 0x69, 0x62 }, /* red */
        { 0xE7, 0x8A, 0x4E }, /* orange */
        { 0xA8, 0x99, 0x84 }  /* sand */
    },
    /* 2: Gigante gaseoso azul/aqua */
    {
        7, 15,
        {
            "    .-----.    ",
            "  .' ~~~~~ '.  ",
            " /  =======  \\ ",
            " |  ~~(O)~~  | ",
            " \\  =======  / ",
            "  '. ~~~~~ .'  ",
            "    '-----'    "
        },
        { 0x7D, 0xAE, 0xA3 }, /* blue */
        { 0x89, 0xB4, 0x82 }, /* aqua */
        { 0xEB, 0xDB, 0xB2 }  /* cream */
    },
    /* 3: Luna / planeta pequeño */
    {
        3, 7,
        {
            " .---. ",
            "( o . )",
            " '---' "
        },
        { 0xA8, 0x99, 0x84 }, /* sand */
        { 0xEB, 0xDB, 0xB2 }, /* cream */
        { 0x92, 0x83, 0x74 }  /* gray */
    },
    /* 4: Planeta violeta con anillo fino */
    {
        3, 13,
        {
            "    .---.    ",
            " --(  ~  )-- ",
            "    '---'    "
        },
        { 0xD3, 0x86, 0x9B }, /* purple */
        { 0xEB, 0xDB, 0xB2 }, /* cream */
        { 0x7D, 0xAE, 0xA3 }  /* blue */
    },
    /* 5: Mundo océano diminuto */
    {
        3, 5,
        {
            " .-. ",
            "(~~~)",
            " '-' "
        },
        { 0x7D, 0xAE, 0xA3 }, /* blue */
        { 0xA9, 0xB6, 0x65 }, /* green */
        { 0xEB, 0xDB, 0xB2 }  /* cream */
    },
    /* 6: Estrella / pequeño sol radiante */
    {
        5, 9,
        {
            "    |    ",
            " \\ .-. / ",
            "--( O )--",
            " / '-' \\ ",
            "    |    "
        },
        { 0xD8, 0xA6, 0x57 }, /* yellow */
        { 0xEB, 0xDB, 0xB2 }, /* cream */
        { 0xE7, 0x8A, 0x4E }  /* orange */
    },
    /* 7: Planeta esmeralda */
    {
        3, 9,
        {
            "  .---.  ",
            " ( # ~ ) ",
            "  '---'  "
        },
        { 0xA9, 0xB6, 0x65 }, /* green */
        { 0x89, 0xB4, 0x82 }, /* aqua */
        { 0xEB, 0xDB, 0xB2 }  /* cream */
    }
};
static const int NUM_PLANET_SPRITES = (int)(sizeof(PLANET_SPRITES) / sizeof(PLANET_SPRITES[0]));

typedef struct {
    float x, y;
    float speed;
    int layer; /* 0 lejana, 1 media, 2 cercana */
    float phase;
    Color col;
    char ch;
} Star;

typedef struct {
    int sprite_idx;
    float x, y;
    float vx, vy;
    bool active;
} Planet;

typedef struct {
    float x, y;
    float vx, vy;
    int tail_len;
    Color head_col;
    Color tail_col;
    bool is_comet;
    bool active;
} Meteor;

typedef struct {
    float x, y;
    int rx, ry;
    Color col;
} Nebula;

typedef struct {
    float x, y;
    float vx, vy;
    Color col;
    char ch;
} Asteroid;

typedef struct {
    float x, y;
    float vx;
    Color col;
} Satellite;

#define MAX_STARS 450
#define MAX_PLANETS 8
#define MAX_METEORS 14
#define MAX_NEBULAE 7
#define MAX_ASTEROIDS 24
#define MAX_SATELLITES 2

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_resized = 1;
static struct termios g_old_tty;
static bool g_tty_saved = false;

static void handle_sigint(int sig) {
    (void)sig;
    g_running = 0;
}

static void handle_sigwinch(int sig) {
    (void)sig;
    g_resized = 1;
}

static void restore_tty(void) {
    if (g_tty_saved) {
        tcsetattr(STDIN_FILENO, TCSADRAIN, &g_old_tty);
        g_tty_saved = false;
    }
    const char *seq = "\033[0m\033[?25h\033[?1049l";
    (void)!write(STDOUT_FILENO, seq, strlen(seq));
}

static double rand_d(void) {
    return (double)rand() / (double)RAND_MAX;
}

static int rand_ri(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

static uint8_t lerp_u8(uint8_t a, uint8_t b, double t) {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return (uint8_t)(a + (b - a) * t);
}

static Color blend_c(Color a, Color b, double t) {
    return (Color){
        lerp_u8(a.r, b.r, t),
        lerp_u8(a.g, b.g, t),
        lerp_u8(a.b, b.b, t)
    };
}

static void get_term_size(int *cols, int *rows) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        *cols = ws.ws_col;
        *rows = ws.ws_row;
    } else {
        *cols = 80;
        *rows = 24;
    }
}

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void put_cell(Cell *fb, int cols, int rows, int x, int y, char ch, Color c, bool bold) {
    if (x < 0 || x >= cols || y < 0 || y >= rows) return;
    if (ch == ' ') return;
    Cell *cell = &fb[y * cols + x];
    cell->ch = ch;
    cell->r = c.r;
    cell->g = c.g;
    cell->b = c.b;
    cell->bold = bold;
}

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buf;

static void buf_append(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 32768;
        while (ncap < b->len + n + 1) ncap *= 2;
        char *p = realloc(b->data, ncap);
        if (!p) return;
        b->data = p;
        b->cap = ncap;
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void init_stars(Star *stars, int cols, int rows) {
    for (int i = 0; i < MAX_STARS; i++) {
        Star *s = &stars[i];
        s->x = (float)(rand_d() * cols);
        s->y = (float)(rand_d() * rows);
        s->phase = (float)(rand_d() * 6.28318);
        int roll = rand() % 10;
        if (roll < 5) {
            s->layer = 0;
            s->speed = 0.25f + (float)rand_d() * 0.35f;
            s->ch = '.';
            s->col = DARK;
        } else if (roll < 8) {
            s->layer = 1;
            s->speed = 0.7f + (float)rand_d() * 0.8f;
            s->ch = (rand() % 4 == 0) ? '+' : '.';
            s->col = (rand() % 3 == 0) ? SAND : GRAY;
        } else {
            s->layer = 2;
            s->speed = 1.6f + (float)rand_d() * 1.4f;
            int r2 = rand() % 4;
            s->ch = (r2 == 0) ? '*' : (r2 == 1 ? '+' : '.');
            s->col = ACCENTS[rand() % NUM_ACCENTS];
        }
    }
}

static void init_planets(Planet *planets, int cols, int rows) {
    for (int i = 0; i < MAX_PLANETS; i++) {
        Planet *p = &planets[i];
        p->sprite_idx = i % NUM_PLANET_SPRITES;
        const PlanetSprite *sp = &PLANET_SPRITES[p->sprite_idx];
        p->active = true;
        p->x = (float)rand_ri(2, cols > sp->w + 4 ? cols - sp->w - 2 : 2);
        p->y = (float)rand_ri(1, rows > sp->h + 2 ? rows - sp->h - 1 : 1);
        float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        p->vx = dir * (0.35f + (float)rand_d() * 0.55f);
        p->vy = (float)((rand_d() - 0.5) * 0.08);
    }
}

static void init_nebulae(Nebula *neb, int cols, int rows) {
    Color nc[7] = { PURPLE, BLUE, AQUA, ORANGE, RED, YELLOW, GREEN };
    for (int i = 0; i < MAX_NEBULAE; i++) {
        neb[i].x = (float)rand_ri(0, cols - 1);
        neb[i].y = (float)rand_ri(0, rows - 1);
        neb[i].rx = rand_ri(8, 17);
        neb[i].ry = rand_ri(3, 6);
        neb[i].col = nc[i % 7];
    }
}

static void init_asteroids(Asteroid *ast, int cols, int rows) {
    const char *chs = "o*,+.";
    for (int i = 0; i < MAX_ASTEROIDS; i++) {
        ast[i].x = (float)(rand_d() * cols);
        ast[i].y = (float)(rand_d() * rows);
        ast[i].vx = (float)((rand() % 2 == 0 ? 1 : -1) * (1.5 + rand_d() * 2.5));
        ast[i].vy = (float)((rand_d() - 0.5) * 0.7);
        ast[i].col = (i % 3 == 0) ? ORANGE : ((i % 3 == 1) ? SAND : GRAY);
        ast[i].ch = chs[rand() % 5];
    }
}

static void init_satellites(Satellite *sat, int cols, int rows) {
    for (int i = 0; i < MAX_SATELLITES; i++) {
        sat[i].x = (float)rand_ri(0, cols - 1);
        sat[i].y = (float)rand_ri(2, rows > 6 ? rows - 3 : 2);
        sat[i].vx = (i % 2 == 0 ? 1.0f : -1.0f) * (4.5f + (float)rand_d() * 2.5f);
        sat[i].col = (i % 2 == 0) ? CREAM : BLUE;
    }
}

static void spawn_meteor(Meteor *meteors, int cols, int rows, bool is_comet) {
    for (int i = 0; i < MAX_METEORS; i++) {
        if (meteors[i].active) continue;
        Meteor *m = &meteors[i];
        m->active = true;
        m->is_comet = is_comet;
        bool from_left = (rand() % 2 == 0);
        if (is_comet) {
            m->y = (float)rand_ri(1, rows > 6 ? rows - 5 : 1);
            m->x = from_left ? -2.0f : (float)(cols + 2);
            m->vx = from_left ? (14.0f + (float)rand_d() * 7.0f) : -(14.0f + (float)rand_d() * 7.0f);
            m->vy = (float)((rand_d() - 0.35) * 3.2);
            m->tail_len = rand_ri(12, 22);
            m->head_col = CREAM;
            m->tail_col = ACCENTS[1 + (rand() % (NUM_ACCENTS - 1))];
        } else {
            /* Estrella fugaz: rápida y diagonal */
            m->x = from_left ? (float)rand_ri(0, cols / 2) : (float)rand_ri(cols / 2, cols - 1);
            m->y = (float)rand_ri(0, rows > 6 ? rows / 2 : 1);
            m->vx = from_left ? (34.0f + (float)rand_d() * 18.0f) : -(34.0f + (float)rand_d() * 18.0f);
            m->vy = 9.0f + (float)rand_d() * 7.0f;
            m->tail_len = rand_ri(6, 13);
            m->head_col = CREAM;
            m->tail_col = ACCENTS[1 + (rand() % (NUM_ACCENTS - 1))];
        }
        return;
    }
}

int main(void) {
    srand((unsigned int)(time(NULL) ^ getpid()));

    struct sigaction sa_int = {0};
    sa_int.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa_int, NULL);
    sigaction(SIGTERM, &sa_int, NULL);

    struct sigaction sa_win = {0};
    sa_win.sa_handler = handle_sigwinch;
    sigaction(SIGWINCH, &sa_win, NULL);

    if (tcgetattr(STDIN_FILENO, &g_old_tty) == 0) {
        g_tty_saved = true;
        struct termios raw = g_old_tty;
        raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSADRAIN, &raw);
    }
    atexit(restore_tty);

    char init_seq[128];
    int init_len = snprintf(
        init_seq, sizeof(init_seq),
        "\033[?1049h\033[?25l\033[48;2;%u;%u;%um\033[2J\033[H",
        BG.r, BG.g, BG.b
    );
    (void)!write(STDOUT_FILENO, init_seq, (size_t)init_len);

    int cols = 80, rows = 24;
    Cell *fb = NULL, *prev_fb = NULL;
    Star stars[MAX_STARS];
    Planet planets[MAX_PLANETS];
    Meteor meteors[MAX_METEORS];
    Nebula nebulae[MAX_NEBULAE];
    Asteroid asteroids[MAX_ASTEROIDS];
    Satellite satellites[MAX_SATELLITES];
    memset(meteors, 0, sizeof(meteors));

    bool paused = false;
    Buf out = {0};
    double last_time = now_sec();
    double t_elapsed = 0.0;
    double next_shooting = last_time + 0.8;
    double next_comet = last_time + 1.8;

    while (g_running) {
        double now = now_sec();
        double dt = now - last_time;
        if (dt > 0.1) dt = 0.1;
        last_time = now;

        for (;;) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(STDIN_FILENO, &rfds);
            struct timeval tv = {0, 0};
            if (select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv) <= 0) break;

            unsigned char ch = 0;
            if (read(STDIN_FILENO, &ch, 1) <= 0) break;

            if (ch == 'q' || ch == 'Q' || ch == 27 || ch == 3) {
                g_running = 0;
                break;
            } else if (ch == ' ' || ch == 'p' || ch == 'P') {
                paused = !paused;
            } else if (ch == 'r' || ch == 'R') {
                g_resized = 1;
            } else if (ch == 's' || ch == 'S') {
                spawn_meteor(meteors, cols, rows, rand() % 3 == 0);
            }
        }
        if (!g_running) break;

        if (g_resized) {
            g_resized = 0;
            get_term_size(&cols, &rows);
            free(fb);
            free(prev_fb);
            size_t total = (size_t)cols * (size_t)rows;
            fb = calloc(total, sizeof(Cell));
            prev_fb = calloc(total, sizeof(Cell));
            for (size_t i = 0; i < total; i++) prev_fb[i].ch = 0;

            init_stars(stars, cols, rows);
            init_planets(planets, cols, rows);
            init_nebulae(nebulae, cols, rows);
            init_asteroids(asteroids, cols, rows);
            init_satellites(satellites, cols, rows);
            memset(meteors, 0, sizeof(meteors));

            char clr[48];
            int clen = snprintf(clr, sizeof(clr), "\033[48;2;%u;%u;%um\033[2J", BG.r, BG.g, BG.b);
            (void)!write(STDOUT_FILENO, clr, (size_t)clen);
        }

        if (!paused && fb && prev_fb) {
            t_elapsed += dt;

            /* Aparición automática de estrellas fugaces y cometas */
            if (now >= next_shooting) {
                spawn_meteor(meteors, cols, rows, false);
                next_shooting = now + 0.8 + rand_d() * 1.6;
            }
            if (now >= next_comet) {
                spawn_meteor(meteors, cols, rows, true);
                next_comet = now + 2.8 + rand_d() * 3.2;
            }

            /* Actualizar asteroides y satélites */
            for (int i = 0; i < MAX_ASTEROIDS; i++) {
                asteroids[i].x += asteroids[i].vx * (float)dt;
                asteroids[i].y += asteroids[i].vy * (float)dt;
                if (asteroids[i].x < 0.0f) asteroids[i].x += (float)cols;
                if (asteroids[i].x >= cols) asteroids[i].x -= (float)cols;
                if (asteroids[i].y < 0.0f) asteroids[i].y += (float)rows;
                if (asteroids[i].y >= rows) asteroids[i].y -= (float)rows;
            }
            for (int i = 0; i < MAX_SATELLITES; i++) {
                satellites[i].x += satellites[i].vx * (float)dt;
                if (satellites[i].vx > 0 && satellites[i].x > cols + 8) satellites[i].x = -8.0f;
                if (satellites[i].vx < 0 && satellites[i].x < -8) satellites[i].x = (float)(cols + 8);
            }

            /* Actualizar estrellas (deriva lenta hacia la izquierda) */
            for (int i = 0; i < MAX_STARS; i++) {
                stars[i].x -= stars[i].speed * (float)dt;
                if (stars[i].x < 0.0f) {
                    stars[i].x += (float)cols;
                    stars[i].y = (float)(rand_d() * rows);
                }
            }

            /* Actualizar planetas */
            for (int i = 0; i < MAX_PLANETS; i++) {
                Planet *p = &planets[i];
                if (!p->active) continue;
                const PlanetSprite *sp = &PLANET_SPRITES[p->sprite_idx];
                p->x += p->vx * (float)dt;
                p->y += p->vy * (float)dt;
                if (p->vx > 0 && p->x > cols + 2) {
                    p->x = (float)(-sp->w - 2);
                    p->y = (float)rand_ri(1, rows > sp->h + 2 ? rows - sp->h - 1 : 1);
                } else if (p->vx < 0 && p->x + sp->w < -2) {
                    p->x = (float)(cols + 2);
                    p->y = (float)rand_ri(1, rows > sp->h + 2 ? rows - sp->h - 1 : 1);
                }
                if (p->y < 0.0f) p->vy = fabsf(p->vy);
                if (p->y + sp->h > rows) p->vy = -fabsf(p->vy);
            }

            /* Actualizar cometas y estrellas fugaces */
            for (int i = 0; i < MAX_METEORS; i++) {
                Meteor *m = &meteors[i];
                if (!m->active) continue;
                m->x += m->vx * (float)dt;
                m->y += m->vy * (float)dt;
                if (m->x < -m->tail_len - 6 || m->x > cols + m->tail_len + 6 ||
                    m->y < -m->tail_len - 6 || m->y > rows + m->tail_len + 6) {
                    m->active = false;
                }
            }

            /* Limpiar framebuffer */
            for (int i = 0; i < cols * rows; i++) {
                fb[i].ch = ' ';
                fb[i].r = BG.r;
                fb[i].g = BG.g;
                fb[i].b = BG.b;
                fb[i].bold = false;
            }

            /* 1. Nebulosas coloridas de fondo */
            for (int i = 0; i < MAX_NEBULAE; i++) {
                Nebula *n = &nebulae[i];
                for (int dy = -n->ry; dy <= n->ry; dy++) {
                    for (int dx = -n->rx; dx <= n->rx; dx++) {
                        double nd = (double)(dx * dx) / (double)(n->rx * n->rx) +
                                    (double)(dy * dy) / (double)(n->ry * n->ry);
                        if (nd > 1.0) continue;
                        int h = ((dx + 31) * 73 + (dy + 17) * 41 + i * 19) & 7;
                        if (nd < 0.60 && (h == 0 || h == 3)) {
                            Color nc = blend_c(n->col, BG, 0.42 + nd * 0.45);
                            put_cell(fb, cols, rows, (int)n->x + dx, (int)n->y + dy, '.', nc, false);
                        } else if (nd < 0.88 && h == 5) {
                            Color nc = blend_c(n->col, BG, 0.60 + nd * 0.30);
                            put_cell(fb, cols, rows, (int)n->x + dx, (int)n->y + dy, ':', nc, false);
                        }
                    }
                }
            }

            /* 2. Estrellas con parallax y parpadeo */
            for (int i = 0; i < MAX_STARS; i++) {
                Star *s = &stars[i];
                double tw = sin(t_elapsed * (1.2 + s->layer * 0.7) + s->phase);
                if (s->layer == 0 && tw < -0.78) continue;
                Color c = s->col;
                if (s->layer == 2 && tw > 0.55) c = CREAM;
                else if (tw < -0.45) c = blend_c(s->col, BG, 0.45);
                put_cell(fb, cols, rows, (int)s->x, (int)s->y, s->ch, c, s->layer == 2 && tw > 0.25);
            }

            /* 2.5 Asteroides pequeños */
            for (int i = 0; i < MAX_ASTEROIDS; i++) {
                put_cell(fb, cols, rows, (int)asteroids[i].x, (int)asteroids[i].y, asteroids[i].ch, asteroids[i].col, false);
            }

            /* 2.7 Galaxias espirales diminutas */
            if (cols >= 40 && rows >= 14) {
                int gx1 = cols / 4;
                int gy1 = rows / 3;
                put_cell(fb, cols, rows, gx1, gy1, '@', CREAM, true);
                put_cell(fb, cols, rows, gx1 - 1, gy1, '~', PURPLE, false);
                put_cell(fb, cols, rows, gx1 + 1, gy1, '~', PURPLE, false);
                put_cell(fb, cols, rows, gx1 - 2, gy1 + 1, '.', BLUE, false);
                put_cell(fb, cols, rows, gx1 + 2, gy1 - 1, '.', BLUE, false);

                int gx2 = (cols * 3) / 4;
                int gy2 = (rows * 2) / 3;
                put_cell(fb, cols, rows, gx2, gy2, '*', CREAM, true);
                put_cell(fb, cols, rows, gx2 - 1, gy2, '~', AQUA, false);
                put_cell(fb, cols, rows, gx2 + 1, gy2, '~', AQUA, false);
                put_cell(fb, cols, rows, gx2 - 2, gy2 - 1, '.', YELLOW, false);
                put_cell(fb, cols, rows, gx2 + 2, gy2 + 1, '.', YELLOW, false);
            }

            /* 3. Planetas */
            for (int i = 0; i < MAX_PLANETS; i++) {
                Planet *p = &planets[i];
                if (!p->active) continue;
                const PlanetSprite *sp = &PLANET_SPRITES[p->sprite_idx];
                int px = (int)p->x;
                int py = (int)p->y;
                for (int ry = 0; ry < sp->h; ry++) {
                    const char *line = sp->lines[ry];
                    for (int rx = 0; line[rx] != '\0'; rx++) {
                        char ch = line[rx];
                        Color c = sp->primary;
                        bool bold = false;
                        if (ch == 'o' || ch == 'O' || ch == '~' || ch == '=' || ch == '#') {
                            c = sp->accent;
                            bold = (ch == 'O' || ch == '#');
                        } else if (ch == '(' || ch == ')' || ch == '`' || ch == '_' || ch == '-' || ch == '/' || ch == '\\' || ch == '|') {
                            if (p->sprite_idx == 0 && ry >= 1 && ry <= 3 && (rx < 5 || rx > 13)) {
                                c = sp->ring;
                                bold = (ry == 2);
                            } else if (p->sprite_idx == 4 && ry == 1 && (rx < 3 || rx > 9)) {
                                c = sp->ring;
                                bold = true;
                            } else if (p->sprite_idx == 6 && (ch == '|' || ch == '/' || ch == '\\' || ch == '-')) {
                                c = sp->ring;
                                bold = true;
                            }
                        }
                        put_cell(fb, cols, rows, px + rx, py + ry, ch, c, bold);
                    }
                }
            }

            /* 3.5 Satélites con baliza parpadeante */
            bool beacon = ((int)(t_elapsed * 4.0) % 2) == 0;
            for (int i = 0; i < MAX_SATELLITES; i++) {
                Satellite *sat = &satellites[i];
                int sx = (int)sat->x;
                int sy = (int)sat->y;
                put_cell(fb, cols, rows, sx - 2, sy, '[', BLUE, false);
                put_cell(fb, cols, rows, sx - 1, sy, '=', AQUA, false);
                put_cell(fb, cols, rows, sx,     sy, 'o', sat->col, true);
                put_cell(fb, cols, rows, sx + 1, sy, '=', AQUA, false);
                put_cell(fb, cols, rows, sx + 2, sy, ']', BLUE, false);
                put_cell(fb, cols, rows, sx,     sy - 1, '*', beacon ? RED : GREEN, true);
            }

            /* 4. Cometas y estrellas fugaces con cola degradada */
            for (int i = 0; i < MAX_METEORS; i++) {
                Meteor *m = &meteors[i];
                if (!m->active) continue;
                float norm = sqrtf(m->vx * m->vx + m->vy * m->vy);
                if (norm < 0.001f) continue;
                float dx = -m->vx / norm;
                float dy = -m->vy / norm;

                for (int k = m->tail_len; k >= 0; k--) {
                    int tx = (int)(m->x + dx * (float)k);
                    int ty = (int)(m->y + dy * (float)k);
                    double t = (double)k / (double)m->tail_len;
                    char ch;
                    if (k == 0) {
                        ch = m->is_comet ? '@' : '*';
                    } else if (m->is_comet) {
                        ch = (k <= 2) ? '=' : (k <= 6 ? '~' : (k <= 12 ? '-' : '.'));
                    } else {
                        ch = (k <= 2) ? ((m->vx > 0) ? '\\' : '/') : (k <= 5 ? '-' : '.');
                    }
                    Color c = (k == 0) ? m->head_col : blend_c(m->tail_col, BG, pow(t, 0.9));
                    put_cell(fb, cols, rows, tx, ty, ch, c, k <= (m->is_comet ? 2 : 1));
                }
            }

            /* Render incremental */
            out.len = 0;
            char tmp[64];
            int last_r = -1, last_g = -1, last_b = -1, last_bold = -1;
            int nbg = snprintf(tmp, sizeof(tmp), "\033[48;2;%u;%u;%um", BG.r, BG.g, BG.b);
            buf_append(&out, tmp, (size_t)nbg);

            for (int y = 0; y < rows; y++) {
                for (int x = 0; x < cols; x++) {
                    int idx = y * cols + x;
                    Cell *c = &fb[idx];
                    Cell *p = &prev_fb[idx];
                    if (c->ch == p->ch && c->r == p->r && c->g == p->g && c->b == p->b && c->bold == p->bold) {
                        continue;
                    }
                    int n = snprintf(tmp, sizeof(tmp), "\033[%d;%dH", y + 1, x + 1);
                    buf_append(&out, tmp, (size_t)n);
                    if (c->r != last_r || c->g != last_g || c->b != last_b || (int)c->bold != last_bold) {
                        n = snprintf(tmp, sizeof(tmp), "\033[%d;38;2;%u;%u;%um", c->bold ? 1 : 0, c->r, c->g, c->b);
                        buf_append(&out, tmp, (size_t)n);
                        last_r = c->r;
                        last_g = c->g;
                        last_b = c->b;
                        last_bold = (int)c->bold;
                    }
                    buf_append(&out, &c->ch, 1);
                    *p = *c;
                }
            }

            if (out.len > (size_t)nbg) {
                (void)!write(STDOUT_FILENO, out.data, out.len);
            }
        }

        struct timespec sleep_ts = { 0, 33000000L }; /* ~30 FPS */
        nanosleep(&sleep_ts, NULL);
    }

    free(fb);
    free(prev_fb);
    free(out.data);
    return 0;
}
