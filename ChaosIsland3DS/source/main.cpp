#include <3ds.h>
#include <citro2d.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static const int SW = 400, SH = 240;
static const int MAP_W = 16, MAP_H = 16;
static const char world[MAP_H][MAP_W + 1] = {
    "################",
    "#......#.......#",
    "#.##...#..##...#",
    "#......#......##",
    "###.####.##....#",
    "#......#.......#",
    "#.##......###..#",
    "#..#..##.......#",
    "#..#......##...#",
    "#......##......#",
    "##.##......##..#",
    "#......#.......#",
    "#..##..#..##...#",
    "#......#.......#",
    "#..............#",
    "################"
};

struct Enemy { float x, y; int hp; bool alive; };
struct Crystal { float x, y; bool taken; };

static float px = 2.5f, py = 2.5f, pa = 0.0f;
static int health = 100, ammo = 12, crystals = 0, score = 0, wave = 1;
static bool gameOver = false, won = false;
static C3D_RenderTarget* topTarget = nullptr;
static C3D_RenderTarget* bottomTarget = nullptr;
static Enemy enemies[] = {
    {7.5f, 2.5f, 2, true}, {12.5f, 5.5f, 2, true},
    {4.5f, 10.5f, 2, true}, {11.5f, 12.5f, 2, true},
    {8.5f, 7.5f, 3, true}
};
static Crystal gems[] = {
    {5.5f, 1.5f, false}, {13.5f, 3.5f, false},
    {2.5f, 8.5f, false}, {9.5f, 10.5f, false},
    {13.5f, 14.5f, false}
};

static inline u32 rgba(int r, int g, int b, int a=255) {
    return ((u32)a << 24) | ((u32)b << 16) | ((u32)g << 8) | (u32)r;
}
static bool wallAt(float x, float y) {
    int mx = (int)x, my = (int)y;
    if (mx < 0 || my < 0 || mx >= MAP_W || my >= MAP_H) return true;
    return world[my][mx] == '#';
}
static float dist(float x1, float y1, float x2, float y2) {
    float dx=x1-x2, dy=y1-y2; return sqrtf(dx*dx+dy*dy);
}
static void rect(C3D_RenderTarget* t, float x,float y,float w,float h,u32 c) {
    C2D_DrawRectSolid(x,y,w,h,0.0f,c);
}
static void drawWorld() {
    C3D_RenderTarget* top = topTarget;
    C2D_TargetClear(top, rgba(15,20,38));
    C2D_SceneBegin(top);

    // Sky and floor.
    rect(top,0,0,SW,SH/2,rgba(34,52,83));
    rect(top,0,SH/2,SW,SH/2,rgba(35,39,45));
    for (int y=SH/2; y<SH; y+=8) {
        int shade = 38 + (y-SH/2)/5;
        rect(top,0,y,SW,8,rgba(shade,shade+3,shade+7));
    }

    const int rays = 200;
    float zbuf[rays];
    for (int i=0;i<rays;i++) {
        float camera = (2.0f*i/rays)-1.0f;
        float rayA = pa + atanf(camera*0.66f);
        float dx=cosf(rayA), dy=sinf(rayA);
        float d=0.04f;
        while (d<18.0f && !wallAt(px+dx*d,py+dy*d)) d+=0.035f;
        float corrected = d*cosf(rayA-pa);
        if (corrected < 0.08f) corrected=0.08f;
        zbuf[i]=corrected;
        int h=(int)(170.0f/corrected);
        if(h>SH)h=SH;
        int topY=SH/2-h/2;
        int shade=210-(int)(corrected*9.0f);
        if(shade<55)shade=55;
        int stripe=((int)(px+dx*d)*3+(int)(py+dy*d)*5)%2;
        u32 col = stripe ? rgba(shade,105+shade/4,66) : rgba(shade/2,125+shade/4,82);
        rect(top, i*2, topY, 2, h, col);
        // Bright wall-top edge gives the scene a chunky arcade look.
        rect(top, i*2, topY, 2, 2, rgba(225,190,105));
    }

    // Collectibles and enemies are billboarded into the ray-cast view.
    for (int pass=0; pass<2; pass++) {
        for (int i=0;i<5;i++) {
            float ox = pass==0 ? gems[i].x : enemies[i].x;
            float oy = pass==0 ? gems[i].y : enemies[i].y;
            bool active = pass==0 ? !gems[i].taken : enemies[i].alive;
            if(!active) continue;
            float dd=dist(px,py,ox,oy);
            float a=atan2f(oy-py,ox-px)-pa;
            while(a > 3.14159f) a-=6.28318f;
            while(a < -3.14159f) a+=6.28318f;
            if(fabsf(a)>0.85f || dd<0.2f) continue;
            int sx=(int)((0.5f+a/1.32f)*SW);
            int size=(int)(72.0f/dd);
            if(size<4)size=4;
            if(size>100)size=100;
            int ray=sx/2;
            if(ray<0||ray>=rays||dd>zbuf[ray]+0.25f) continue;
            int sy=SH/2-size/2;
            if(pass==0) {
                rect(top,sx-size/4,sy-size/4,size/2,size/2,rgba(40,245,255));
                rect(top,sx-size/6,sy-size/6,size/3,size/3,rgba(230,255,255));
            } else {
                rect(top,sx-size/3,sy-size/3,size*2/3,size*2/3,rgba(210,65,70));
                rect(top,sx-size/5,sy-size/4,size*2/5,size/4,rgba(255,190,80));
                rect(top,sx-size/4,sy+size/5,size/2,3,rgba(30,20,20));
            }
        }
    }

    // Crosshair.
    rect(top,196,118,8,3,rgba(255,255,255));
    rect(top,199,115,2,9,rgba(255,255,255));

    // Lower screen: mini-map and status panel.
    C3D_RenderTarget* bottom=bottomTarget;
    C2D_TargetClear(bottom,rgba(13,17,27));
    C2D_SceneBegin(bottom);
    rect(bottom,8,8,144,144,rgba(25,31,42));
    for(int y=0;y<MAP_H;y++) for(int x=0;x<MAP_W;x++)
        if(world[y][x]=='#') rect(bottom,12+x*8,12+y*8,7,7,rgba(95,112,125));
    for(int i=0;i<5;i++) if(!gems[i].taken)
        rect(bottom,12+(int)gems[i].x*8,12+(int)gems[i].y*8,5,5,rgba(30,235,255));
    for(int i=0;i<5;i++) if(enemies[i].alive)
        rect(bottom,12+(int)enemies[i].x*8,12+(int)enemies[i].y*8,5,5,rgba(235,70,75));
    rect(bottom,12+(int)px*8-2,12+(int)py*8-2,6,6,rgba(255,240,100));

    // HUD bars and icons.
    rect(bottom,164,18,220,18,rgba(45,52,67));
    rect(bottom,166,20,health*2,14, health>35?rgba(70,220,125):rgba(245,75,65));
    rect(bottom,164,52,220,3,rgba(75,87,105));
    rect(bottom,164,70,10,10,rgba(40,240,255));
    rect(bottom,164,94,10,10,rgba(255,195,70));
    rect(bottom,164,118,10,10,rgba(220,75,75));
    // Tiny tick marks encode ammo, crystals and score.
    for(int i=0;i<12;i++) rect(bottom,180+i*8,70,5,10,i<ammo?rgba(255,195,70):rgba(65,65,70));
    for(int i=0;i<5;i++) rect(bottom,180+i*18,94,12,10,i<crystals?rgba(40,240,255):rgba(55,65,75));
    for(int i=0;i<5;i++) rect(bottom,180+i*18,118,12,10,i<score/100?rgba(255,210,80):rgba(55,65,75));

    // Simple text overlay using the console on the bottom screen.
    C2D_Flush();
    printf("\x1b[1;20HPOCKET ROYALE: CHAOS ISLAND");
    printf("\x1b[3;20HHEALTH: %d     AMMO: %d",health,ammo);
    printf("\x1b[5;20HCRYSTALS: %d / 5",crystals);
    printf("\x1b[7;20HSCORE: %d",score);
    printf("\x1b[9;20HD-PAD: MOVE / TURN");
    printf("\x1b[10;20HA: PULSE BLAST");
    printf("\x1b[11;20HB: RELOAD");
    printf("\x1b[13;20HFIND 5 CRYSTALS, THEN");
    printf("\x1b[14;20HREACH THE GOLDEN EXIT!");
    if(gameOver) {
        printf("\x1b[17;20HGAME OVER - PRESS START");
    } else if(won) {
        printf("\x1b[17;20HISLAND CLEARED! YOU WIN!");
    } else {
        printf("\x1b[17;20HENEMIES: HUNTING YOU...");
    }
}

static void resetGame() {
    px=2.5f; py=2.5f; pa=0; health=100; ammo=12; crystals=0; score=0;
    gameOver=false; won=false;
    for(int i=0;i<5;i++){ enemies[i].alive=true; enemies[i].hp=(i==4?3:2); gems[i].taken=false; }
}
static void updateGame(u32 held,u32 down) {
    if(gameOver||won) {
        if(down&KEY_START) resetGame();
        return;
    }
    const float turn=0.045f, step=0.075f;
    if(held&KEY_LEFT) pa-=turn;
    if(held&KEY_RIGHT) pa+=turn;
    float move=0;
    if(held&KEY_UP) move=step;
    if(held&KEY_DOWN) move=-step;
    float nx=px+cosf(pa)*move, ny=py+sinf(pa)*move;
    if(!wallAt(nx,py))px=nx;
    if(!wallAt(px,ny))py=ny;

    // Strafe with X/Y.
    float side=0;
    if(held&KEY_X)side=step;
    if(held&KEY_Y)side=-step;
    nx=px+cosf(pa+1.5708f)*side; ny=py+sinf(pa+1.5708f)*side;
    if(!wallAt(nx,py))px=nx;
    if(!wallAt(px,ny))py=ny;

    // Collect crystals by walking close to them.
    for(int i=0;i<5;i++) if(!gems[i].taken && dist(px,py,gems[i].x,gems[i].y)<0.48f) {
        gems[i].taken=true; crystals++; score+=100;
    }
    // A blast damages the closest enemy roughly in front of the player.
    if((down&KEY_A) && ammo>0) {
        ammo--;
        int target=-1; float best=4.0f;
        for(int i=0;i<5;i++) if(enemies[i].alive) {
            float a=atan2f(enemies[i].y-py,enemies[i].x-px)-pa;
            while(a>3.14159f)a-=6.28318f;
            while(a< -3.14159f)a+=6.28318f;
            float d=dist(px,py,enemies[i].x,enemies[i].y);
            if(fabsf(a)<0.20f && d<best) {best=d;target=i;}
        }
        if(target>=0) {
            enemies[target].hp--;
            if(enemies[target].hp<=0){enemies[target].alive=false;score+=250;}
        }
    }
    if(down&KEY_B) ammo=12;

    // Enemies slowly chase, but cannot pass through walls.
    for(int i=0;i<5;i++) if(enemies[i].alive) {
        float dx=px-enemies[i].x,dy=py-enemies[i].y;
        float d=sqrtf(dx*dx+dy*dy);
        if(d>0.65f && d<8.0f) {
            float ex=enemies[i].x+(dx/d)*0.012f;
            float ey=enemies[i].y+(dy/d)*0.012f;
            if(!wallAt(ex,enemies[i].y))enemies[i].x=ex;
            if(!wallAt(enemies[i].x,ey))enemies[i].y=ey;
        } else if(d<=0.65f) {
            static int hurtTick=0;
            if(++hurtTick>28){health-=8;hurtTick=0;}
        }
    }
    if(health<=0)gameOver=true;
    if(crystals==5 && px>13.1f && py>13.1f) {won=true;score+=1000;}
}

int main(int argc,char* argv[]) {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM,nullptr);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottomTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    resetGame();

    while(aptMainLoop()) {
        hidScanInput();
        u32 held=hidKeysHeld(), down=hidKeysDown();
        if(down&KEY_START) {
            if(gameOver||won) resetGame();
        }
        updateGame(held,down);
        drawWorld();
        C2D_Flush();
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
