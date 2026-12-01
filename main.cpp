
#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <algorithm>

using namespace std;

const float PI = 3.1415926f;
const float BALL_RADIUS = 0.65f;
const float GRAVITY = 19.0f;

struct Platform
{
    float start, end, height;
    bool spikes;
    bool leaves;
    bool bounce;
    float spikeX;
    float leafX;
};

struct Egg
{
    float x, y;
    bool collected;
};

struct Rock
{
    float x, y;
};

vector<Platform> platforms;
vector<Egg> eggs;
vector<Rock> rocks;

// Player
float ballX = 3.0f;
float ballY = BALL_RADIUS;
float velocityY = 0;
float ballRotation = 0;

float cameraX = 3.0f;
float cameraY = 0;

float lastGroundHeight = 0;

bool grounded = true;
bool secondJump = false;
bool gameOver = false;
bool paused = false;

bool leftPressed = false;
bool rightPressed = false;

int score = 0;
int themeNumber = 0;

// --------------------------------------------------
// THEME COLORS
// --------------------------------------------------

struct Theme
{
    float bgR, bgG, bgB;
    float groundR, groundG, groundB;
    float grassR, grassG, grassB;
    float plantR, plantG, plantB;
};

Theme themes[10] =
{
    // Tropical Ocean
    {0.02f,0.30f,0.55f, 0.32f,0.20f,0.12f, 0.10f,0.75f,0.30f, 0.05f,0.65f,0.32f},
    // Magical Coral Garden
    {0.28f,0.07f,0.38f, 0.25f,0.12f,0.30f, 0.95f,0.40f,0.75f, 0.85f,0.25f,0.80f},
    // Deep Sea
    {0.005f,0.025f,0.18f, 0.08f,0.12f,0.25f, 0.10f,0.55f,0.75f, 0.15f,0.85f,0.95f},
    // Treasure Kingdom
    {0.10f,0.25f,0.38f, 0.40f,0.25f,0.10f, 0.95f,0.70f,0.15f, 1.0f,0.55f,0.05f},
    // Frozen Ocean
    {0.35f,0.65f,0.85f, 0.35f,0.55f,0.70f, 0.75f,0.95f,1.0f, 0.30f,0.85f,1.0f},
    // Volcanic Sea
    {0.22f,0.035f,0.06f, 0.20f,0.08f,0.08f, 0.95f,0.25f,0.08f, 1.0f,0.45f,0.05f},
    // Candy Reef
    {0.40f,0.18f,0.40f, 0.35f,0.18f,0.35f, 1.0f,0.55f,0.75f, 0.45f,0.95f,0.80f},
    // Ancient Ocean Ruins
    {0.12f,0.22f,0.25f, 0.28f,0.25f,0.18f, 0.45f,0.65f,0.35f, 0.65f,0.75f,0.30f},
    // Neon Ocean
    {0.025f,0.015f,0.18f, 0.12f,0.08f,0.30f, 0.10f,0.95f,0.85f, 0.85f,0.10f,1.0f},
    // Golden Ocean
    {0.40f,0.20f,0.05f, 0.35f,0.20f,0.08f, 1.0f,0.75f,0.20f, 1.0f,0.40f,0.10f}
};

const char* themeNames[10] =
{
    "TROPICAL OCEAN", "MAGICAL CORAL", "DEEP SEA",
    "TREASURE KINGDOM", "FROZEN OCEAN", "VOLCANIC SEA",
    "CANDY REEF", "ANCIENT RUINS", "NEON OCEAN", "GOLDEN OCEAN"
};

Theme currentTheme()
{
    return themes[themeNumber % 10];
}

// --------------------------------------------------
// BASIC 3D OBJECTS
// --------------------------------------------------

void drawSphere(float x,float y,float z,float r,
                float red,float green,float blue)
{
    glPushMatrix();

    glTranslatef(x,y,z);
    glColor3f(red,green,blue);

    glutSolidSphere(r,20,20);

    glPopMatrix();
}

void drawCube(float x,float y,float z,
              float sx,float sy,float sz,
              float red,float green,float blue)
{
    glPushMatrix();

    glTranslatef(x,y,z);
    glScalef(sx,sy,sz);

    glColor3f(red,green,blue);

    glutSolidCube(1);

    glPopMatrix();
}

// --------------------------------------------------
// PLATFORM GENERATION
// --------------------------------------------------

void generatePlatform()
{
    float lastEnd = 17.0f;
    float lastHeight = 0.0f;

    if(!platforms.empty())
    {
        lastEnd = platforms.back().end;
        lastHeight = platforms.back().height;
    }

    int level = score / 50;

    // Platform length varies: short, medium and long.
    float length;
    int lengthType = rand() % 3;
    if(lengthType == 0)
        length = 5.5f + (rand()%30)/10.0f;
    else if(lengthType == 1)
        length = 9.0f + (rand()%40)/10.0f;
    else
        length = 14.0f + (rand()%50)/10.0f;

    // Keep gaps playable while making them different.
    float maxGap = 3.2f + level*0.12f;
    if(maxGap > 4.5f) maxGap = 4.5f;
    float gap = 1.8f + (rand()%100)/100.0f * (maxGap-1.8f);

    float newHeight = lastHeight;
    int pathType = rand()%10;

    // Some paths are deliberately much lower. The ball takes
    // approximately one second to fall to these platforms.
    if(pathType == 0 && lastHeight > -2.0f)
        newHeight = lastHeight - 8.5f;
    else if(pathType == 1)
        newHeight = lastHeight + 1.5f;
    else if(pathType == 2)
        newHeight = lastHeight - 1.5f;
    else if(pathType == 3)
        newHeight = lastHeight + 0.8f;
    else if(pathType == 4)
        newHeight = lastHeight - 0.8f;

    // Prevent the route from drifting too far vertically.
    if(newHeight > 7.0f) newHeight = 7.0f;
    if(newHeight < -10.0f) newHeight = -10.0f;

    float newStart = lastEnd + gap;
    float newEnd = newStart + length;

    Platform p;
    p.start = newStart;
    p.end = newEnd;
    p.height = newHeight;

    int obstacleChance = 15 + level*3;
    if(obstacleChance > 35) obstacleChance = 35;

    p.spikes = (rand()%100 < obstacleChance);
    p.leaves = (length > 10.0f && rand()%100 < 65);
    p.bounce = (rand()%100 < 12);
    p.spikeX = newStart + length*0.55f;
    p.leafX = newStart + length*0.35f;

    platforms.push_back(p);

    for(float x=newStart+2.0f; x<newEnd-1.0f; x+=4.0f)
        eggs.push_back({x,newHeight+1.5f,false});

    if(p.leaves)
        eggs.push_back({p.leafX,newHeight+4.0f,false});

    if(rand()%6==0 && !p.spikes)
        rocks.push_back({newStart+length*0.78f,newHeight+0.7f});
}

void generateWorld()
{
    while(!platforms.empty() &&
          platforms.back().end < ballX+75)
    {
        generatePlatform();
    }
}

// --------------------------------------------------
// FIND PLATFORM
// --------------------------------------------------

int findPlatform(float x,float &height)
{
    for(int i=0;i<(int)platforms.size();i++)
    {
        if(x>=platforms[i].start &&
           x<=platforms[i].end)
        {
            height=platforms[i].height;
            return i;
        }
    }

    return -1;
}

// --------------------------------------------------
// UNDERWATER BACKGROUND
// --------------------------------------------------

void drawBackground()
{
    Theme t = currentTheme();

    drawCube(cameraX,cameraY+12,-15,190,100,1,t.bgR,t.bgG,t.bgB);

    // Every 50 points changes the complete underwater environment.
    switch(themeNumber % 10)
    {
        case 0: // Tropical Ocean: fish, bubbles, coral and seaweed
            for(int i=0;i<35;i++)
            {
                float x=cameraX-35+i*2.3f;
                float y=cameraY+2+(i%8)*1.6f;
                glPushMatrix(); glTranslatef(x,y,-7);
                glColor3f(0.65f,0.90f,1.0f);
                glutWireSphere(0.22f,10,10); glPopMatrix();
            }
            for(int i=0;i<12;i++)
            {
                float x=cameraX-35+i*7, y=cameraY+6+(i%4)*2;
                drawSphere(x,y,-8,0.52f,1.0f,0.55f,0.22f);
                drawSphere(x+0.48f,y,-8,0.23f,1.0f,0.82f,0.20f);
            }
            for(int i=-7;i<20;i++)
            {
                float x=cameraX+i*7;
                glLineWidth(5); glColor3f(t.plantR,t.plantG,t.plantB);
                glBegin(GL_LINE_STRIP);
                glVertex3f(x,cameraY-9,-4); glVertex3f(x-0.6f,cameraY-6,-4);
                glVertex3f(x+0.5f,cameraY-4,-4); glVertex3f(x,cameraY-2,-4);
                glEnd();
            }
            for(int i=-4;i<16;i++)
            {
                float x=cameraX+i*10;
                drawSphere(x,cameraY-7,-3,0.7f,1.0f,0.30f,0.50f);
                drawSphere(x-0.5f,cameraY-6,-3,0.45f,1.0f,0.50f,0.65f);
                drawSphere(x+0.5f,cameraY-6,-3,0.45f,1.0f,0.40f,0.65f);
            }
            break;

        case 1: // Magical Coral Garden: glowing fantasy coral
            for(int i=-8;i<18;i++)
            {
                float x=cameraX+i*6;
                drawSphere(x,cameraY-6,-5,1.0f,1.0f,0.2f,0.7f);
                drawSphere(x-0.6f,cameraY-4,-5,0.7f,0.7f,0.3f,1.0f);
                drawSphere(x+0.6f,cameraY-4,-5,0.7f,0.2f,0.9f,0.9f);
                glPushMatrix(); glTranslatef(x,cameraY-3,-6);
                glColor3f(0.9f,0.5f,1.0f); glutSolidCone(0.65f,2.5f,12,12); glPopMatrix();
            }
            for(int i=0;i<22;i++)
                drawSphere(cameraX-32+i*3,cameraY+4+(i%5)*2,-8,0.20f,1.0f,0.8f,1.0f);
            break;

        case 2: // Deep Sea: jellyfish and dark rocks
            for(int i=0;i<10;i++)
            {
                float x=cameraX-30+i*7, y=cameraY+5+(i%4)*3;
                drawSphere(x,y,-7,0.9f,0.3f,0.2f,1.0f);
                glColor3f(0.2f,0.9f,1.0f); glLineWidth(3);
                glBegin(GL_LINES);
                for(int j=0;j<4;j++)
                { glVertex3f(x+j*0.3f-0.4f,y,-7); glVertex3f(x+j*0.3f-0.4f,y-1.8f,-7); }
                glEnd();
            }
            for(int i=-7;i<15;i++)
                drawSphere(cameraX+i*8,cameraY-7,-6,1.2f,0.05f,0.3f,0.7f);
            break;

        case 3: // Treasure Kingdom: ruins, treasure and pearls
            for(int i=-6;i<15;i++)
            {
                float x=cameraX+i*9;
                drawCube(x,cameraY-5,-6,2.0f,2.0f,1,0.8f,0.5f,0.08f);
                drawSphere(x,cameraY-2.5f,-6,0.65f,1.0f,0.8f,0.1f);
                drawSphere(x+1,cameraY-3.5f,-6,0.35f,0.2f,0.9f,1.0f);
            }
            for(int i=0;i<15;i++)
                drawSphere(cameraX-30+i*4,cameraY+4+(i%3)*2,-8,0.3f,1.0f,0.85f,0.1f);
            break;

        case 4: // Frozen Ocean: ice spikes and snow bubbles
            for(int i=-8;i<18;i++)
            {
                float x=cameraX+i*6;
                glPushMatrix(); glTranslatef(x,cameraY-5,-6);
                glColor3f(0.75f,0.95f,1.0f); glutSolidCone(1.0f,4.0f,8,8); glPopMatrix();
                drawSphere(x+2,cameraY-7,-7,0.7f,0.4f,0.85f,1.0f);
            }
            for(int i=0;i<18;i++)
                drawSphere(cameraX-30+i*4,cameraY+5+(i%5)*2,-8,0.18f,1,1,1);
            break;

        case 5: // Volcanic Sea: dark rocks and glowing lava
            for(int i=-8;i<18;i++)
            {
                float x=cameraX+i*7;
                drawSphere(x,cameraY-7,-7,1.5f,0.3f,0.08f,0.05f);
                drawSphere(x+1,cameraY-5,-6,0.45f,1.0f,0.2f,0.02f);
                drawSphere(x-1,cameraY-4,-6,0.35f,1.0f,0.55f,0.05f);
            }
            for(int i=0;i<15;i++)
                drawSphere(cameraX-30+i*4,cameraY+4+(i%4)*2,-8,0.25f,1.0f,0.25f,0.05f);
            break;

        case 6: // Candy Reef: colorful rounded coral
            for(int i=-8;i<18;i++)
            {
                float x=cameraX+i*6;
                drawSphere(x,cameraY-6,-6,1.0f,1.0f,0.4f,0.7f);
                drawSphere(x+1,cameraY-4,-6,0.7f,0.4f,0.9f,1.0f);
                drawSphere(x-1,cameraY-4,-6,0.65f,1.0f,0.8f,0.2f);
            }
            for(int i=0;i<15;i++)
                drawSphere(cameraX-30+i*4,cameraY+5+(i%4)*2,-8,0.35f,1.0f,0.6f,0.9f);
            break;

        case 7: // Ancient Ocean Ruins: pillars and old stone arches
            for(int i=-7;i<15;i++)
            {
                float x=cameraX+i*9;
                drawCube(x,cameraY-5,-6,1.5f,6.0f,1.5f,0.45f,0.55f,0.35f);
                drawCube(x,cameraY-1.5f,-6,2.5f,0.7f,2.0f,0.65f,0.55f,0.25f);
                drawSphere(x,cameraY+2,-6,0.45f,0.2f,0.8f,0.55f);
            }
            break;

        case 8: // Neon Ocean: glowing neon coral
            for(int i=-8;i<18;i++)
            {
                float x=cameraX+i*6;
                drawSphere(x,cameraY-5,-6,0.8f,0.0f,1.0f,0.9f);
                drawSphere(x+1,cameraY-3,-6,0.6f,0.9f,0.1f,1.0f);
                glLineWidth(4); glColor3f(0.0f,1.0f,0.9f);
                glBegin(GL_LINES); glVertex3f(x,cameraY-3,-5); glVertex3f(x+1,cameraY+1,-5); glEnd();
            }
            break;

        case 9: // Golden Ocean: golden coral and glowing pearls
            for(int i=-8;i<18;i++)
            {
                float x=cameraX+i*7;
                drawSphere(x,cameraY-6,-6,1.0f,1.0f,0.65f,0.1f);
                drawSphere(x+1,cameraY-4,-6,0.6f,1.0f,0.85f,0.25f);
                drawSphere(x-1,cameraY-4,-6,0.6f,1.0f,0.4f,0.05f);
            }
            for(int i=0;i<18;i++)
                drawSphere(cameraX-30+i*4,cameraY+5+(i%5)*2,-8,0.25f,1.0f,0.9f,0.4f);
            break;
    }
}

// --------------------------------------------------
// DRAW PLATFORM
// --------------------------------------------------

void drawPlatform(Platform p)
{
    Theme t=currentTheme();

    float center=(p.start+p.end)/2;
    float length=p.end-p.start;

    // Main platform
    drawCube(center,p.height-0.65f,0,
             length,1.3f,5,
             t.groundR,t.groundG,t.groundB);

    // Top surface
    drawCube(center,p.height-0.05f,0,
             length,0.15f,5,
             t.grassR,t.grassG,t.grassB);

    // Small grass details
    for(float x=p.start+0.8f;x<p.end;x+=2.5f)
    {
        drawCube(x,p.height+0.08f,2.3f,
                 0.35f,0.15f,0.12f,
                 t.grassR,t.grassG,t.grassB);
    }

    // Spikes
    if(p.spikes)
    {
        for(int i=0;i<3;i++)
        {
            float sx=p.spikeX+(i-1)*0.65f;

            glPushMatrix();

            glTranslatef(sx,p.height+0.05f,0);
            glColor3f(0.95f,0.20f,0.15f);

            glutSolidCone(0.35f,0.9f,12,12);

            glPopMatrix();
        }
    }

    // Bounce pad
    if(p.bounce)
    {
        drawCube(p.start+length*0.72f,
                 p.height+0.22f,0,
                 1.8f,0.35f,2.0f,
                 0.10f,0.90f,1.0f);

        drawSphere(p.start+length*0.72f,
                   p.height+0.48f,0,
                   0.25f,1.0f,1.0f,0.3f);
    }

    // Long curved seaweed leaves on selected large platforms
    if(p.leaves)
    {
        float x=p.leafX;
        glLineWidth(8);
        for(int i=0;i<4;i++)
        {
            float side=(i-1.5f)*0.65f;
            glColor3f(t.plantR,t.plantG,t.plantB);
            glBegin(GL_LINE_STRIP);
            glVertex3f(x,p.height,side);
            glVertex3f(x-0.7f,p.height+0.8f,side);
            glVertex3f(x+0.4f,p.height+1.7f,side);
            glVertex3f(x-0.5f,p.height+2.5f,side);
            glEnd();
            drawSphere(x-0.5f,p.height+2.5f,side,0.18f,t.plantR,t.plantG,t.plantB);
        }
    }
}

// --------------------------------------------------
// EGGS
// --------------------------------------------------

void drawEgg(Egg e)
{
    if(e.collected)
        return;

    glPushMatrix();

    glTranslatef(e.x,e.y,0);
    glScalef(0.42f,0.60f,0.42f);

    glColor3f(1.0f,0.82f,0.05f);

    glutSolidSphere(1,20,20);

    glPopMatrix();

    drawSphere(e.x-0.12f,e.y+0.18f,0.35f,
               0.09f,1,1,0.8f);
}

// --------------------------------------------------
// ROCKS
// --------------------------------------------------

void drawRock(Rock r)
{
    drawSphere(r.x,r.y,0,0.65f,
               0.40f,0.32f,0.38f);

    drawSphere(r.x-0.35f,r.y+0.12f,0,0.38f,
               0.55f,0.42f,0.48f);

    drawSphere(r.x+0.35f,r.y+0.10f,0,0.38f,
               0.50f,0.38f,0.45f);
}

// --------------------------------------------------
// PLAYER BALL
// --------------------------------------------------

void drawBall()
{
    glPushMatrix();

    glTranslatef(ballX,ballY,0);
    glRotatef(ballRotation,0,0,1);

    glColor3f(0.95f,0.12f,0.25f);

    glutSolidSphere(BALL_RADIUS,32,32);

    // Shine
    drawSphere(-0.22f,0.28f,0.48f,
               0.14f,1,0.65f,0.7f);

    // Eyes
    drawSphere(-0.22f,0.12f,0.57f,
               0.09f,0,0,0);

    drawSphere(0.22f,0.12f,0.57f,
               0.09f,0,0,0);

    // Smile
    glColor3f(0,0,0);
    glLineWidth(3);

    glBegin(GL_LINE_STRIP);

    glVertex3f(-0.15f,-0.15f,0.58f);
    glVertex3f(0,-0.22f,0.62f);
    glVertex3f(0.15f,-0.15f,0.58f);

    glEnd();

    glPopMatrix();
}

// --------------------------------------------------
// TEXT AND HUD
// --------------------------------------------------

void drawText(float x,float y,string s)
{
    glRasterPos2f(x,y);

    for(char c:s)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18,c);
}

void drawHUD()
{
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(0,800,0,600);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Score panel
    glColor3f(0.02f,0.12f,0.30f);

    glBegin(GL_QUADS);

    glVertex2f(15,535);
    glVertex2f(240,535);
    glVertex2f(240,590);
    glVertex2f(15,590);

    glEnd();

    stringstream ss;
    ss<<"SCORE: "<<score;

    glColor3f(1,1,1);
    drawText(30,562,ss.str());

    // Pause / Play button beside the score
    glColor3f(0.10f,0.75f,0.90f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(275,562);
    for(int i=0;i<=40;i++)
    {
        float a=2.0f*PI*i/40.0f;
        glVertex2f(275+18*cos(a),562+18*sin(a));
    }
    glEnd();

    glColor3f(1,1,1);
    if(paused)
    {
        // Play triangle
        glBegin(GL_TRIANGLES);
        glVertex2f(270,552);
        glVertex2f(270,572);
        glVertex2f(284,562);
        glEnd();
    }
    else
    {
        // Pause bars
        glBegin(GL_QUADS);
        glVertex2f(268,553); glVertex2f(273,553);
        glVertex2f(273,571); glVertex2f(268,571);
        glVertex2f(277,553); glVertex2f(282,553);
        glVertex2f(282,571); glVertex2f(277,571);
        glEnd();
    }

    drawText(535,562,"UNDERWATER ADVENTURE");

    if(paused && !gameOver)
    {
        glColor3f(1.0f,0.95f,0.35f);
        drawText(355,470,"PAUSED");
        glColor3f(1,1,1);
        drawText(305,440,"Click PLAY or press P to continue");
    }

    stringstream levelText;
    levelText<<"THEME: "<<themeNames[themeNumber%10];

    drawText(30,520,levelText.str());

    if(gameOver)
    {
        glColor3f(0.02f,0.08f,0.20f);

        glBegin(GL_QUADS);

        glVertex2f(200,180);
        glVertex2f(600,180);
        glVertex2f(600,420);
        glVertex2f(200,420);

        glEnd();

        glColor3f(1,0.25f,0.20f);
        drawText(340,350,"GAME OVER!");

        glColor3f(1,1,1);

        stringstream result;
        result<<"YOUR SCORE: "<<score;

        drawText(320,305,result.str());
        drawText(285,250,"PRESS R TO RESTART");
    }

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
}

// --------------------------------------------------
// DISPLAY
// --------------------------------------------------

void display()
{
    Theme t=currentTheme();

    glClearColor(t.bgR,t.bgG,t.bgB,1);

    glClear(GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(
        cameraX,cameraY+4,20,
        cameraX,cameraY+1,0,
        0,1,0
    );

    drawBackground();

    // Platforms
    for(auto p:platforms)
    {
        if(p.end>cameraX-30 &&
           p.start<cameraX+45)
        {
            drawPlatform(p);
        }
    }

    // Eggs
    for(auto e:eggs)
    {
        if(!e.collected &&
           e.x>cameraX-25 &&
           e.x<cameraX+40)
        {
            drawEgg(e);
        }
    }

    // Rocks
    for(auto r:rocks)
    {
        if(r.x>cameraX-25 &&
           r.x<cameraX+40)
        {
            drawRock(r);
        }
    }

    drawBall();

    drawHUD();

    glutSwapBuffers();
}

// --------------------------------------------------
// PHYSICS AND GAME UPDATE
// --------------------------------------------------

void update(int value)
{
    const float dt=0.016f;

    if(!gameOver && !paused)
    {
        // Change theme every 50 points
        themeNumber=(score/50)%10;

        // Horizontal movement: LEFT really moves backward, RIGHT moves forward
        float currentSpeed=4.8f;
        float direction=1.0f;

        if(rightPressed)
        {
            currentSpeed=6.5f;
            direction=1.0f;
        }
        else if(leftPressed)
        {
            currentSpeed=4.8f;
            direction=-1.0f;
        }

        float oldX=ballX;
        float oldY=ballY;

        ballX+=direction*currentSpeed*dt;

        // Gravity
        if(!grounded)
        {
            velocityY-=GRAVITY*dt;
            ballY+=velocityY*dt;
        }

        // Check platform landing
        float groundHeight=0;

        int platformIndex=findPlatform(ballX,groundHeight);

        if(!grounded && platformIndex!=-1 &&
           velocityY<=0)
        {
            float platformTop=groundHeight+BALL_RADIUS;

            if(oldY>=platformTop &&
               ballY<=platformTop)
            {
                ballY=platformTop;
                velocityY=0;

                grounded=true;
                secondJump=false;

                lastGroundHeight=groundHeight;

                // Bounce pad
                if(platforms[platformIndex].bounce)
                {
                    velocityY=14.5f;
                    grounded=false;
                    secondJump=false;
                }
            }
        }

        // If player walks into a gap
        if(grounded && platformIndex==-1)
        {
            grounded=false;
            velocityY=0;
        }

        // Keep ball on platform
        if(grounded && platformIndex!=-1)
        {
            ballY=groundHeight+BALL_RADIUS;
            lastGroundHeight=groundHeight;
        }

        // Ball rotation
        ballRotation-=direction*currentSpeed*25.0f*dt;

        // Egg collection
        for(auto &e:eggs)
        {
            if(!e.collected)
            {
                float dx=ballX-e.x;
                float dy=ballY-e.y;

                if(sqrt(dx*dx+dy*dy)<1.0f)
                {
                    e.collected=true;
                    score+=10;
                }
            }
        }

        // Spike collision
        if(grounded && platformIndex!=-1)
        {
            Platform p=platforms[platformIndex];

            if(p.spikes &&
               fabs(ballX-p.spikeX)<1.35f)
            {
                gameOver=true;
            }
        }

        // Rock collision
        for(auto r:rocks)
        {
            float dx=fabs(ballX-r.x);
            float dy=fabs(ballY-r.y);

            if(dx<0.9f && dy<1.0f)
            {
                gameOver=true;
            }
        }

        // Falling detection
        if(ballY<lastGroundHeight-12.0f)
        {
            gameOver=true;
        }

        // Camera follows player
        cameraX=ballX;
        cameraY+=(ballY-cameraY)*0.08f;

        // Generate new platforms
        generateWorld();

        // Remove old platforms
        while(platforms.size()>2 &&
              platforms[1].end<ballX-40)
        {
            platforms.erase(platforms.begin());
        }

        while(!eggs.empty() &&
              eggs.front().x<ballX-40)
        {
            eggs.erase(eggs.begin());
        }

        while(!rocks.empty() &&
              rocks.front().x<ballX-40)
        {
            rocks.erase(rocks.begin());
        }
    }

    glutPostRedisplay();

    glutTimerFunc(16,update,0);
}

// --------------------------------------------------
// JUMP
// --------------------------------------------------

void keyboard(unsigned char key,int x,int y)
{
    if(key=='p' || key=='P')
    {
        if(!gameOver) paused=!paused;
    }

    if(key==' ' && !gameOver && !paused)
    {
        if(grounded)
        {
            velocityY=11.5f;
            grounded=false;
            secondJump=false;
        }
        else if(!secondJump)
        {
            velocityY=10.0f;
            secondJump=true;
        }
    }

    if(key=='r' || key=='R')
    {
        ballX=3.0f;
        ballY=BALL_RADIUS;

        velocityY=0;
        ballRotation=0;

        cameraX=3.0f;
        cameraY=0;

        lastGroundHeight=0;

        grounded=true;
        secondJump=false;
        gameOver=false;
        paused=false;

        score=0;
        themeNumber=0;

        leftPressed=false;
        rightPressed=false;

        platforms.clear();
        eggs.clear();
        rocks.clear();

        // Starting platform
        platforms.push_back({
            0,18,0,false,false,false,0,0
        });

        for(int i=0;i<10;i++)
            generatePlatform();
    }
}

// --------------------------------------------------
// ARROW KEYS
// --------------------------------------------------

void specialDown(int key,int x,int y)
{
    if(key==GLUT_KEY_LEFT)
        leftPressed=true;

    if(key==GLUT_KEY_RIGHT)
        rightPressed=true;
}

void specialUp(int key,int x,int y)
{
    if(key==GLUT_KEY_LEFT)
        leftPressed=false;

    if(key==GLUT_KEY_RIGHT)
        rightPressed=false;
}

// --------------------------------------------------
// MOUSE: click the HUD pause/play button
// --------------------------------------------------
void mouseClick(int button,int state,int x,int y)
{
    if(button==GLUT_LEFT_BUTTON && state==GLUT_DOWN)
    {
        int screenY=600-y;
        if(x>=250 && x<=300 && screenY>=535 && screenY<=590 && !gameOver)
            paused=!paused;
    }
}

// --------------------------------------------------
// INITIALIZATION
// --------------------------------------------------

void init()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    glShadeModel(GL_SMOOTH);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(55,800.0/600.0,0.1,250);

    glMatrixMode(GL_MODELVIEW);

    platforms.push_back({
        0,18,0,false,false,false,0,0
    });

    for(int i=0;i<10;i++)
        generatePlatform();
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main(int argc,char** argv)
{
    srand((unsigned)time(NULL));

    glutInit(&argc,argv);

    glutInitDisplayMode(
        GLUT_DOUBLE |
        GLUT_RGB |
        GLUT_DEPTH
    );

    glutInitWindowSize(800,600);

    glutCreateWindow("3D Underwater Adventure - 10 Changing Worlds");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouseClick);

    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);

    glutTimerFunc(16,update,0);

    glutMainLoop();

    return 0;
}
