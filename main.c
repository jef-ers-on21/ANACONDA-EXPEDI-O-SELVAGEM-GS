#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("ANACONDA_EXPEDICAO_GS", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_W 512
#define LIST_SIZE (256 * 1024)

static unsigned int __attribute__((aligned(16))) display_list[LIST_SIZE / 4];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

typedef struct {
    float x, z;
    int found;
} ResearchPoint;

static float player_x = 0.0f;
static float player_z = 8.0f;
static int discoveries = 0;
static int current_message = 0;
static int running = 1;

static ResearchPoint points[] = {
    {-12.0f, -18.0f, 0},
    { 18.0f, -30.0f, 0},
    {  7.0f,  22.0f, 0},
    {-28.0f,  12.0f, 0}
};
#define POINT_COUNT (sizeof(points) / sizeof(points[0]))

static const Vertex quad_vertices[] = {
    {0xFF315B27, -100.0f, 0.0f, -100.0f},
    {0xFF315B27,  100.0f, 0.0f, -100.0f},
    {0xFF315B27,  100.0f, 0.0f,  100.0f},
    {0xFF315B27, -100.0f, 0.0f,  100.0f}
};

static const Vertex cube_vertices[] = {
    /* front */
    {0xFFFFFFFF,-0.5f,-0.5f, 0.5f},{0xFFFFFFFF, 0.5f,-0.5f, 0.5f},{0xFFFFFFFF, 0.5f, 0.5f, 0.5f},
    {0xFFFFFFFF,-0.5f,-0.5f, 0.5f},{0xFFFFFFFF, 0.5f, 0.5f, 0.5f},{0xFFFFFFFF,-0.5f, 0.5f, 0.5f},
    /* back */
    {0xFFFFFFFF, 0.5f,-0.5f,-0.5f},{0xFFFFFFFF,-0.5f,-0.5f,-0.5f},{0xFFFFFFFF,-0.5f, 0.5f,-0.5f},
    {0xFFFFFFFF, 0.5f,-0.5f,-0.5f},{0xFFFFFFFF,-0.5f, 0.5f,-0.5f},{0xFFFFFFFF, 0.5f, 0.5f,-0.5f},
    /* left */
    {0xFFFFFFFF,-0.5f,-0.5f,-0.5f},{0xFFFFFFFF,-0.5f,-0.5f, 0.5f},{0xFFFFFFFF,-0.5f, 0.5f, 0.5f},
    {0xFFFFFFFF,-0.5f,-0.5f,-0.5f},{0xFFFFFFFF,-0.5f, 0.5f, 0.5f},{0xFFFFFFFF,-0.5f, 0.5f,-0.5f},
    /* right */
    {0xFFFFFFFF, 0.5f,-0.5f, 0.5f},{0xFFFFFFFF, 0.5f,-0.5f,-0.5f},{0xFFFFFFFF, 0.5f, 0.5f,-0.5f},
    {0xFFFFFFFF, 0.5f,-0.5f, 0.5f},{0xFFFFFFFF, 0.5f, 0.5f,-0.5f},{0xFFFFFFFF, 0.5f, 0.5f, 0.5f},
    /* top */
    {0xFFFFFFFF,-0.5f, 0.5f, 0.5f},{0xFFFFFFFF, 0.5f, 0.5f, 0.5f},{0xFFFFFFFF, 0.5f, 0.5f,-0.5f},
    {0xFFFFFFFF,-0.5f, 0.5f, 0.5f},{0xFFFFFFFF, 0.5f, 0.5f,-0.5f},{0xFFFFFFFF,-0.5f, 0.5f,-0.5f},
    /* bottom */
    {0xFFFFFFFF,-0.5f,-0.5f,-0.5f},{0xFFFFFFFF, 0.5f,-0.5f,-0.5f},{0xFFFFFFFF, 0.5f,-0.5f, 0.5f},
    {0xFFFFFFFF,-0.5f,-0.5f,-0.5f},{0xFFFFFFFF, 0.5f,-0.5f, 0.5f},{0xFFFFFFFF,-0.5f,-0.5f, 0.5f}
};

static void draw_cube(float x, float y, float z, float sx, float sy, float sz, unsigned int color)
{
    Vertex verts[36];
    int i;
    for (i = 0; i < 36; ++i) {
        verts[i] = cube_vertices[i];
        verts[i].color = color;
    }

    sceGumPushMatrix();
    {
        ScePspFVector3 pos = {x, y, z};
        ScePspFVector3 scale = {sx, sy, sz};
        sceGumTranslate(&pos);
        sceGumScale(&scale);
        sceGuDrawArray(GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            36, 0, verts);
    }
    sceGumPopMatrix();
}

static void draw_ground_and_river(void)
{
    sceGumPushMatrix();
    sceGuDrawArray(GU_TRIANGLE_FAN,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        4, 0, quad_vertices);
    sceGumPopMatrix();

    /* Rio azul atravessando a área central da floresta */
    draw_cube(0.0f, 0.035f, -12.0f, 18.0f, 0.04f, 100.0f, 0xFF9A713B);
    draw_cube(0.0f, 0.06f, -12.0f, 13.0f, 0.035f, 100.0f, 0xFFB56A24);
}

static void draw_tree(float x, float z, float height)
{
    draw_cube(x, height * 0.38f, z, 0.65f, height * 0.76f, 0.65f, 0xFF55351F);
    draw_cube(x, height * 0.92f, z, 3.0f, 2.6f, 3.0f, 0xFF24551D);
    draw_cube(x + 0.8f, height * 1.12f, z - 0.5f, 1.8f, 1.8f, 1.8f, 0xFF2F7025);
}

static void draw_forest(void)
{
    int i;
    /* Distribuição determinística de árvores; corredor do rio fica mais aberto. */
    for (i = -8; i <= 8; ++i) {
        float x1 = (float)i * 7.0f - 22.0f;
        float x2 = (float)i * 7.0f + 22.0f;
        float z = -45.0f + (float)((i * i * 7) % 17);
        draw_tree(x1, z, 4.5f + (float)((i + 8) % 3));
        draw_tree(x2, z - 8.0f, 5.0f + (float)((i + 5) % 3));
        if (i % 2 == 0) {
            draw_tree(x1 - 4.0f, z + 23.0f, 5.0f);
            draw_tree(x2 + 3.0f, z + 18.0f, 4.5f);
        }
    }
}

static void draw_research_markers(void)
{
    int i;
    for (i = 0; i < POINT_COUNT; ++i) {
        if (!points[i].found) {
            draw_cube(points[i].x, 0.65f, points[i].z, 0.8f, 1.3f, 0.8f, 0xFF22DDEE);
        }
    }
}

static void draw_player(void)
{
    /* Personagem provisório feito de blocos 3D: roupa, mochila e cabeça. */
    draw_cube(player_x, 0.95f, player_z, 0.85f, 1.35f, 0.48f, 0xFF3A7542);
    draw_cube(player_x, 1.85f, player_z, 0.58f, 0.58f, 0.55f, 0xFFB98B63);
    draw_cube(player_x, 0.95f, player_z + 0.34f, 0.55f, 0.95f, 0.22f, 0xFF65401F);
    draw_cube(player_x - 0.23f, 0.22f, player_z, 0.25f, 0.45f, 0.30f, 0xFF292929);
    draw_cube(player_x + 0.23f, 0.22f, player_z, 0.25f, 0.45f, 0.30f, 0xFF292929);
}

static void draw_anaconda_hint(void)
{
    /* Silhueta simples de anaconda para indicar a área da primeira investigação. */
    draw_cube(8.0f, 0.22f, -35.0f, 0.65f, 0.35f, 3.5f, 0xFF287A32);
    draw_cube(8.5f, 0.30f, -36.5f, 0.55f, 0.38f, 0.75f, 0xFF318D39);
}

static void check_research(SceCtrlData pad)
{
    int i;
    if (!(pad.Buttons & PSP_CTRL_CROSS)) return;

    for (i = 0; i < POINT_COUNT; ++i) {
        float dx = player_x - points[i].x;
        float dz = player_z - points[i].z;
        if (!points[i].found && (dx * dx + dz * dz) < 16.0f) {
            points[i].found = 1;
            discoveries++;
            current_message = 1;
            return;
        }
    }
    current_message = 2;
}

static void update_player(void)
{
    SceCtrlData pad;
    float ax, ay;
    sceCtrlReadBufferPositive(&pad, 1);

    ax = ((float)pad.Lx - 128.0f) / 128.0f;
    ay = ((float)pad.Ly - 128.0f) / 128.0f;

    if (fabsf(ax) < 0.18f) ax = 0.0f;
    if (fabsf(ay) < 0.18f) ay = 0.0f;

    player_x += ax * 0.22f;
    player_z += ay * 0.22f;

    /* Limites do mapa inicial */
    if (player_x < -75.0f) player_x = -75.0f;
    if (player_x >  75.0f) player_x =  75.0f;
    if (player_z < -85.0f) player_z = -85.0f;
    if (player_z >  85.0f) player_z =  85.0f;

    check_research(pad);
    if (pad.Buttons & PSP_CTRL_START) running = 0;
}

static void render_scene(void)
{
    ScePspFVector3 eye = {player_x, 8.0f, player_z + 13.0f};
    ScePspFVector3 center = {player_x, 0.8f, player_z - 1.0f};
    ScePspFVector3 up = {0.0f, 1.0f, 0.0f};

    sceGuStart(GU_DIRECT, display_list);
    sceGuClearColor(0xFF87B8D8);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(48.0f, 16.0f / 9.0f, 0.5f, 250.0f);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumLookAt(&eye, &center, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    sceGuColor(0xFFFFFFFF);
    draw_ground_and_river();
    draw_forest();
    draw_anaconda_hint();
    draw_research_markers();
    draw_player();

    sceGuFinish();
    sceGuSync(0, 0);
}

int main(int argc, char *argv[])
{
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    pspDebugScreenInit();

    sceGuInit();
    sceGuStart(GU_DIRECT, display_list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, (void *)0x88000, BUF_W);
    sceGuDepthBuffer((void *)0x110000, BUF_W);
    sceGuOffset(2048 - (SCREEN_W / 2), 2048 - (SCREEN_H / 2));
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_CULL_FACE);
    sceGuEnable(GU_CLIP_PLANES);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    while (running) {
        update_player();
        render_scene();

        pspDebugScreenSetXY(1, 1);
        pspDebugScreenSetTextColor(0xFFFFFFFF);
        pspDebugScreenPrintf("ANACONDA: EXPEDICAO SELVAGEM GS  -  V0.1");
        pspDebugScreenSetXY(1, 2);
        pspDebugScreenPrintf("Pesquisa: %d/%d   Analógico: mover   X: investigar", discoveries, (int)POINT_COUNT);
        pspDebugScreenSetXY(1, 3);
        if (current_message == 1) {
            pspDebugScreenPrintf("Amostra registrada! Nova descoberta.");
            current_message = 0;
        } else if (current_message == 2) {
            pspDebugScreenPrintf("Nenhum vestigio aqui. Procure os marcadores azuis.");
            current_message = 0;
        } else {
            pspDebugScreenPrintf("Explore a floresta e investigue os marcadores azuis.");
        }
        pspDebugScreenSetXY(1, 4);
        pspDebugScreenPrintf("START: sair");
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
