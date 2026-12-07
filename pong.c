#include <SDL.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#define WIN_W 640
#define WIN_H 480
#define PADDLE_W 14
#define PADDLE_H 54
#define PADDLE_SPEED 300.0f
#define PADDLE_MARGIN 76
#define LEFT_X PADDLE_MARGIN
#define RIGHT_X (WIN_W - PADDLE_MARGIN - PADDLE_W)
#define BALL_SIZE 10
#define BALL_SPEED 300.0f
#define BALL_MAX 600.0f
#define BALL_INC 10.0f
#define WIN_SCORE 15
#define SCORED_MS 1000
#define OVER_MS 2000
#define CENTER_X 319
#define NET_SEGMENTS 30
#define NET_W 6
#define NET_H 10
#define SCALE 4
#define SCORE_SCALE 12
#define SCORE_GAP 36
#define SCORE_Y 30
#define AUDIO_RATE 22050
#define PADDLE_SAMPLES 706
#define WALL_SAMPLES 706
#define SCORE_SAMPLES 11025

typedef enum { ST_TITLE, ST_PLAY, ST_SCORE, ST_OVER } State;

typedef struct {
    SDL_Window *win;
    SDL_Renderer *ren;
    State state;
    Uint32 state_start;
    int score[2];
    float pad_y[2];
    float bx, by, bvx, bvy, bspeed;
    int serve_dir;
    int winner;
} Game;

static const int DIGITS[10][5] = {
    {7,5,5,5,7},
    {2,6,2,2,7},
    {7,1,7,4,7},
    {7,1,7,1,7},
    {5,5,7,1,1},
    {7,4,7,1,7},
    {7,4,7,5,7},
    {7,1,1,1,1},
    {7,5,7,5,7},
    {7,5,7,1,7}
};

static const int GLYPH_P[5] = {7,5,7,4,4};
static const int GLYPH_O[5] = {7,5,5,5,7};
static const int GLYPH_N[5] = {5,7,7,7,5};
static const int GLYPH_G[5] = {7,4,7,5,7};
static const int GLYPH_W[5] = {5,5,5,7,5};
static const int GLYPH_I[5] = {7,2,2,2,7};
static const int GLYPH_S[5] = {7,4,7,1,7};

static const int *TITLE_GLYPHS[4] = { GLYPH_P, GLYPH_O, GLYPH_N, GLYPH_G };

static int audio_ok = 0;
static SDL_AudioDeviceID audio_dev = 0;
static Uint8 snd_paddle[PADDLE_SAMPLES * 2];
static Uint8 snd_wall[WALL_SAMPLES * 2];
static Uint8 snd_score[SCORE_SAMPLES * 2];

static const Uint8 *audio_play_buf = NULL;
static int audio_play_len = 0;
static int audio_play_pos = 0;

static void audio_callback(void *userdata, Uint8 *stream, int len)
{
    (void)userdata;
    int i;
    for (i = 0; i < len; i++) {
        if (audio_play_buf && audio_play_pos < audio_play_len) {
            stream[i] = audio_play_buf[audio_play_pos++];
        } else {
            stream[i] = 0;
        }
    }
}

static void make_square_s16(Uint8 *buf, int samples, float freq)
{
    Sint16 *p = (Sint16 *)buf;
    double phase = 0.0;
    for (int i = 0; i < samples; i++) {
        p[i] = ((int)phase & 1) ? -16000 : 16000;
        phase += (double)freq / (double)AUDIO_RATE;
    }
}

static void audio_init(void)
{
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = audio_callback;
    want.userdata = NULL;

    audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (audio_dev > 0) {
        audio_ok = 1;
        SDL_PauseAudioDevice(audio_dev, 0);
    } else {
        char msg[256];
        snprintf(msg, sizeof(msg), "Audio unavailable:\n%s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Pong-BG Audio", msg, NULL);
    }
}

static void play_sound(const Uint8 *buf, int len)
{
    if (audio_ok && buf && len > 0) {
        SDL_LockAudioDevice(audio_dev);
        audio_play_buf = buf;
        audio_play_len = len;
        audio_play_pos = 0;
        SDL_UnlockAudioDevice(audio_dev);
    }
}

static void draw_glyph_scaled(SDL_Renderer *r, int x, int y, const int *glyph, int scale)
{
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (glyph[row] & (1 << (2 - col))) {
                SDL_Rect rect = { x + col * scale, y + row * scale, scale, scale };
                SDL_RenderFillRect(r, &rect);
            }
        }
    }
}

static void draw_glyph(SDL_Renderer *r, int x, int y, const int *glyph)
{
    draw_glyph_scaled(r, x, y, glyph, SCALE);
}

static void draw_glyphs(SDL_Renderer *r, int x, int y, const int **glyphs, int count)
{
    for (int i = 0; i < count; i++) {
        draw_glyph(r, x + i * (3 * SCALE + SCALE), y, glyphs[i]);
    }
}

/* side: 0 = left player, 1 = right player.
 * Digits are drawn in normal reading order (tens, ones) but the whole
 * block is anchored right next to the centre net, growing outward
 * away from the centre as the score reaches double digits -
 * matching the look of the original TV-game scoreboard. */
static void draw_score(SDL_Renderer *r, int score, int side)
{
    int tens = score / 10;
    int ones = score % 10;

    if (tens < 0) tens = 0;
    if (tens > 9) tens = 9;
    if (ones < 0) ones = 0;
    if (ones > 9) ones = 9;

    int digit_w = 3 * SCORE_SCALE;
    int digit_gap = SCORE_SCALE;

    if (side == 0) {
        int ones_x = CENTER_X - SCORE_GAP - digit_w;
        draw_glyph_scaled(r, ones_x, SCORE_Y, DIGITS[ones], SCORE_SCALE);
        if (tens > 0) {
            int tens_x = ones_x - digit_gap - digit_w;
            draw_glyph_scaled(r, tens_x, SCORE_Y, DIGITS[tens], SCORE_SCALE);
        }
    } else {
        int start_x = CENTER_X + SCORE_GAP;
        if (tens > 0) {
            draw_glyph_scaled(r, start_x, SCORE_Y, DIGITS[tens], SCORE_SCALE);
            draw_glyph_scaled(r, start_x + digit_w + digit_gap, SCORE_Y, DIGITS[ones], SCORE_SCALE);
        } else {
            draw_glyph_scaled(r, start_x, SCORE_Y, DIGITS[ones], SCORE_SCALE);
        }
    }
}

static void draw_net(SDL_Renderer *r)
{
    SDL_Rect rect;
    int step = WIN_H / NET_SEGMENTS;
    int yoff = (step - NET_H) / 2;

    for (int i = 0; i < NET_SEGMENTS; i++) {
        rect.x = CENTER_X;
        rect.y = i * step + yoff;
        rect.w = NET_W;
        rect.h = NET_H;
        SDL_RenderFillRect(r, &rect);
    }
}

static void draw_title(SDL_Renderer *r)
{
    int total_w = 4 * (3 * SCALE) + 3 * SCALE;
    int x = (WIN_W - total_w) / 2;
    int y = 150;

    draw_glyphs(r, x, y, TITLE_GLYPHS, 4);

    if ((SDL_GetTicks() / 400) % 2 == 0) {
        SDL_Rect ball = { (WIN_W - BALL_SIZE) / 2, 200, BALL_SIZE, BALL_SIZE };
        SDL_RenderFillRect(r, &ball);
    }
}

static void draw_winner(SDL_Renderer *r, int winner)
{
    const int *glyphs[5] = { DIGITS[winner + 1], GLYPH_W, GLYPH_I, GLYPH_N, GLYPH_S };
    int total_w = 5 * (3 * SCALE) + 4 * SCALE;
    int x = (WIN_W - total_w) / 2;
    int y = 150;

    draw_glyphs(r, x, y, glyphs, 5);
}

static void render(const Game *g)
{
    SDL_SetRenderDrawColor(g->ren, 0, 0, 0, 255);
    SDL_RenderClear(g->ren);
    SDL_SetRenderDrawColor(g->ren, 255, 255, 255, 255);

    draw_net(g->ren);

    SDL_Rect rect;
    rect.x = LEFT_X;
    rect.y = (int)g->pad_y[0];
    rect.w = PADDLE_W;
    rect.h = PADDLE_H;
    SDL_RenderFillRect(g->ren, &rect);

    rect.x = RIGHT_X;
    rect.y = (int)g->pad_y[1];
    SDL_RenderFillRect(g->ren, &rect);

    rect.x = (int)g->bx;
    rect.y = (int)g->by;
    rect.w = BALL_SIZE;
    rect.h = BALL_SIZE;
    SDL_RenderFillRect(g->ren, &rect);

    draw_score(g->ren, g->score[0], 0);
    draw_score(g->ren, g->score[1], 1);

    if (g->state == ST_TITLE) {
        draw_title(g->ren);
    } else if (g->state == ST_OVER) {
        draw_winner(g->ren, g->winner);
    }

    SDL_RenderPresent(g->ren);
}

static void reset_ball(Game *g, int dir)
{
    g->serve_dir = dir;
    g->bx = (WIN_W - BALL_SIZE) / 2.0f;
    g->by = (WIN_H - BALL_SIZE) / 2.0f;
    g->bspeed = BALL_SPEED;
    g->bvx = (dir > 0) ? BALL_SPEED : -BALL_SPEED;
    g->bvy = 0.0f;
}

static void start_game(Game *g, Uint32 now)
{
    g->score[0] = 0;
    g->score[1] = 0;
    g->pad_y[0] = (WIN_H - PADDLE_H) / 2.0f;
    g->pad_y[1] = g->pad_y[0];
    g->winner = -1;
    reset_ball(g, -1);
    g->state = ST_PLAY;
    g->state_start = now;
}

static void game_new(Game *g, Uint32 now)
{
    g->state = ST_TITLE;
    g->state_start = now;
    g->score[0] = 0;
    g->score[1] = 0;
    g->pad_y[0] = (WIN_H - PADDLE_H) / 2.0f;
    g->pad_y[1] = g->pad_y[0];
    g->winner = -1;
    reset_ball(g, -1);
}

static void paddle_bounce(Game *g, int side)
{
    float center = g->pad_y[side] + PADDLE_H / 2.0f;
    float ball_center = g->by + BALL_SIZE / 2.0f;
    float rel = (ball_center - center) / (PADDLE_H / 2.0f);

    if (rel < -1.0f) rel = -1.0f;
    if (rel > 1.0f) rel = 1.0f;

    g->bspeed += BALL_INC;
    if (g->bspeed > BALL_MAX) g->bspeed = BALL_MAX;

    float angle = rel * 0.785398f;
    float cos_a = cosf(angle);
    float sin_a = sinf(angle);

    if (side == 0) {
        g->bx = (float)(LEFT_X + PADDLE_W);
        g->bvx = g->bspeed * cos_a;
    } else {
        g->bx = (float)(RIGHT_X - BALL_SIZE);
        g->bvx = -g->bspeed * cos_a;
    }
    g->bvy = g->bspeed * sin_a;

    play_sound(snd_paddle, PADDLE_SAMPLES);
}

static void update_pads(Game *g, const Uint8 *keys, float dt)
{
    if (keys[SDL_SCANCODE_W]) g->pad_y[0] -= PADDLE_SPEED * dt;
    if (keys[SDL_SCANCODE_S]) g->pad_y[0] += PADDLE_SPEED * dt;
    if (keys[SDL_SCANCODE_UP]) g->pad_y[1] -= PADDLE_SPEED * dt;
    if (keys[SDL_SCANCODE_DOWN]) g->pad_y[1] += PADDLE_SPEED * dt;

    for (int i = 0; i < 2; i++) {
        float limit = (float)(WIN_H - PADDLE_H);
        if (g->pad_y[i] < 0.0f) g->pad_y[i] = 0.0f;
        else if (g->pad_y[i] > limit) g->pad_y[i] = limit;
    }
}

static void score_point(Game *g, int scorer, Uint32 now)
{
    g->score[scorer]++;
    play_sound(snd_score, SCORE_SAMPLES);
    reset_ball(g, (scorer == 0) ? 1 : -1);
    g->state_start = now;

    if (g->score[scorer] >= WIN_SCORE) {
        g->winner = scorer;
        g->state = ST_OVER;
    } else {
        g->state = ST_SCORE;
    }
}

static void update_ball(Game *g, float dt, Uint32 now)
{
    g->bx += g->bvx * dt;
    g->by += g->bvy * dt;

    if (g->by <= 0.0f) {
        g->by = 0.0f;
        g->bvy = -g->bvy;
        play_sound(snd_wall, WALL_SAMPLES);
    } else if (g->by >= (float)(WIN_H - BALL_SIZE)) {
        g->by = (float)(WIN_H - BALL_SIZE);
        g->bvy = -g->bvy;
        play_sound(snd_wall, WALL_SAMPLES);
    }

    if (g->bvx < 0.0f &&
        g->bx <= (float)(LEFT_X + PADDLE_W) &&
        g->bx + (float)BALL_SIZE >= (float)LEFT_X &&
        g->by <= g->pad_y[0] + (float)PADDLE_H &&
        g->by + (float)BALL_SIZE >= g->pad_y[0]) {
        paddle_bounce(g, 0);
    } else if (g->bvx > 0.0f &&
               g->bx + (float)BALL_SIZE >= (float)RIGHT_X &&
               g->bx <= (float)(RIGHT_X + PADDLE_W) &&
               g->by <= g->pad_y[1] + (float)PADDLE_H &&
               g->by + (float)BALL_SIZE >= g->pad_y[1]) {
        paddle_bounce(g, 1);
    }

    if (g->bx + (float)BALL_SIZE < 0.0f) {
        score_point(g, 1, now);
    } else if (g->bx > (float)WIN_W) {
        score_point(g, 0, now);
    }
}

static void update(Game *g, const Uint8 *keys, float dt, Uint32 now)
{
    switch (g->state) {
    case ST_PLAY:
        update_pads(g, keys, dt);
        update_ball(g, dt, now);
        break;
    case ST_SCORE:
        if (now - g->state_start >= SCORED_MS) {
            g->state = ST_PLAY;
            g->state_start = now;
        }
        break;
    case ST_OVER:
        if (now - g->state_start >= OVER_MS) {
            g->state = ST_TITLE;
        }
        break;
    default:
        break;
    }
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }

    Game g;
    g.win = SDL_CreateWindow(
        "Респром Гейм 2 (AY-3-8500)",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIN_W,
        WIN_H,
        SDL_WINDOW_SHOWN
    );

    if (!g.win) {
        SDL_Log("SDL_CreateWindow: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    g.ren = SDL_CreateRenderer(g.win, -1, SDL_RENDERER_ACCELERATED);
    if (!g.ren) {
        g.ren = SDL_CreateRenderer(g.win, -1, 0);
    }

    if (!g.ren) {
        SDL_Log("SDL_CreateRenderer: %s", SDL_GetError());
        SDL_DestroyWindow(g.win);
        SDL_Quit();
        return 1;
    }

    make_square_s16(snd_paddle, PADDLE_SAMPLES, 976.0f);
    make_square_s16(snd_wall, WALL_SAMPLES, 488.0f);
    make_square_s16(snd_score, SCORE_SAMPLES, 244.0f);

    audio_init();
    game_new(&g, SDL_GetTicks());

    int running = 1;
    Uint32 prev = SDL_GetTicks();

    while (running) {
        Uint32 frame_start = SDL_GetTicks();
        float dt = (float)(frame_start - prev) / 1000.0f;
        prev = frame_start;
        if (dt > 0.033f) dt = 0.033f;

        const Uint8 *keys = SDL_GetKeyboardState(NULL);

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                switch (e.key.keysym.sym) {
                case SDLK_ESCAPE:
                    running = 0;
                    break;
                case SDLK_SPACE:
                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    if (g.state == ST_TITLE || g.state == ST_OVER) {
                        start_game(&g, frame_start);
                    }
                    break;
                default:
                    break;
                }
            }
        }

        update(&g, keys, dt, frame_start);
        render(&g);

        Uint32 elapsed = SDL_GetTicks() - frame_start;
        if (elapsed < 16) {
            SDL_Delay(16 - elapsed);
        }
    }

    if (audio_ok) {
        SDL_CloseAudioDevice(audio_dev);
    }
    SDL_DestroyRenderer(g.ren);
    SDL_DestroyWindow(g.win);
    SDL_Quit();

    return 0;
}