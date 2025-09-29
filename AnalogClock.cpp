#include <GL/glut.h>
#include <cmath>
#include <ctime>
#include <chrono>
#include <string>
#include <windows.h>
#include <cstdio>

#ifdef _WIN32
#endif


static int winW = 720, winH = 720;
constexpr float PI = 3.14159265358979323846f;

// ---  Theme ---
struct Theme {
    // face gradients (dark navy)
    float face1In[3]  = {0.10f, 0.13f, 0.18f};
    float face1Out[3] = {0.06f, 0.08f, 0.12f};

    float face2In[3]  = {0.12f, 0.16f, 0.22f};
    float face2Out[3] = {0.08f, 0.11f, 0.16f};

    // rim band
    float rimIn[3]   = {0.18f, 0.24f, 0.32f};
    float rimOut[3]  = {0.09f, 0.12f, 0.18f};

    // pendulum
    float rod[3]     = {0.78f, 0.84f, 0.92f};

    float primOut[3] = {0.10f, 0.14f, 0.22f};
    float primIn[3]  = {0.65f, 0.75f, 0.90f};

    // marks and hands
    float tickHour[3] = {0.10f, 0.78f, 0.95f};
    float tick[3]     = {0.85f, 0.88f, 0.93f};

    float numeral[3] = {0.92f, 0.95f, 0.99f};

    float hrLight[3]  = {0.92f, 0.94f, 0.98f};
    float hrDark [3]  = {0.46f, 0.52f, 0.60f};
    float minLight[3] = {0.93f, 0.95f, 0.99f};
    float minDark [3] = {0.48f, 0.54f, 0.64f};

    float hands[3]   = {0.73f, 0.75f, 0.79f};
    float second[3]  = {0.10f, 0.78f, 0.95f};

    // background and labels
    float bg[4]   = {0.95f,0.97f,1.00f,1};
    float text[4] = {0.78f, 0.86f, 0.98f, 0.35f};
} th;

inline void tickBeep(){
    #ifdef _WIN32
        Beep(1200, 100);   // first beep, 80 ms
        Beep(1200, 100);   // second beep
    #else
        std::this_thread::sleep_for(std::chrono::milliseconds(220));
    #endif
}

static int lastBeepSec = -1;
void maybeBeep(){
    using namespace std::chrono;
    auto tp = system_clock::now();
    std::time_t tt = system_clock::to_time_t(tp);
    std::tm* lt = std::localtime(&tt);

    int sec = lt->tm_sec;
    if(sec == 0 && sec != lastBeepSec){
        tickBeep();
    }
    lastBeepSec = sec;
}

// ---- gradient primitives ----
void radialDisc(float cx,float cy,float r, const float cInner[3], const float cOuter[3], int seg=256)
{
    glBegin(GL_TRIANGLE_FAN);
    glColor3fv(cInner);
    glVertex2f(cx,cy);
    glColor3fv(cOuter);
    for(int i=0;i<=seg;i++){
        float a = 2*PI*i/seg;
        glVertex2f(cx + r*std::cos(a), cy + r*std::sin(a));
    }
    glEnd();
}
void radialRing(float cx,float cy,float r0,float r1, const float c0[3], const float c1[3], int seg=256)
{
    glBegin(GL_TRIANGLE_STRIP);
    for(int i=0;i<=seg;i++){
        float a = 2*PI*i/seg;
        float ca = std::cos(a), sa = std::sin(a);
        glColor3fv(c0);
        glVertex2f(cx + r0*ca, cy + r0*sa);

        glColor3fv(c1);
        glVertex2f(cx + r1*ca, cy + r1*sa);
    }
    glEnd();
}

void circleOutline(float cx,float cy,float r,float w=2,int seg=256){
    glLineWidth(w);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<seg;i++){
        float a=2*PI*i/seg;
        glVertex2f(cx+r*std::cos(a), cy+r*std::sin(a));
    }
    glEnd();
}

inline const char* roman12(int n){
    static const char* stdv[13]  = {"","I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII"};
    return stdv[n];
}

// ---- big stroke text  ----
void drawStrokeCentered(float x,float y,const std::string& s,float hPixels, float thickness=2.0f){
    // GLUT stroke font units: approx 119 units tall for ROMAN; normalize to 1.0
    const float glyphH = 119.05f;
    float scale = hPixels / glyphH;

    float W=0;
    for(char c: s) W += glutStrokeWidth(GLUT_STROKE_ROMAN, c);
    float x0 = x - 0.5f*W*scale;

    glPushMatrix();
    glTranslatef(x0, y, 0);
    glScalef(scale, scale, 1);

    glLineWidth(thickness);
    for(char c: s){
        glutStrokeCharacter(GLUT_STROKE_ROMAN, c);
    }
    glPopMatrix();
}

void drawShadowRing(float cx , float cy, float R, float shadowIn  ,float shadowOut, float op){
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_TRIANGLE_STRIP);
    for(int i=0;i<=256;i++){
        float a = 2*PI*i/256;
        float c = std::cos(a), s = std::sin(a);

        glColor4f(0,0,0,op);
        glVertex2f(cx + R*shadowIn*c, cy + R*shadowIn*s);

        glColor4f(0,0,0,0);
        glVertex2f(cx + R*shadowOut*c, cy + R*shadowOut*s);
    }
    glEnd();
    glDisable(GL_BLEND);
}

// ---- face ----
inline float angleCW(float frac) {
    return PI*0.5f - 2.0f*PI*frac;
}

void drawFace(float cx,float cy,float R){

    radialDisc(cx, cy, R*0.965f, th.face1In, th.face1Out, 256);
    radialDisc(cx, cy, R*0.60f,  th.face2In, th.face2Out, 256);
    radialRing(cx, cy, R*0.90f, R*0.97f, th.rimIn, th.rimOut, 256);

    glColor3fv(th.rod);
    circleOutline(cx,cx,R*0.05f,1.0f,256);
    circleOutline(cx,cx,R*0.06f,1.0f,256);
    circleOutline(cx,cx,R*0.07f,1.0f,256);

    drawShadowRing(cx,cy,R,0.97f,1.02f,0.15f);


    for (int i = 0; i < 60; i++) {
        float a = angleCW(i / 60.0f);
        float c = std::cos(a), s = std::sin(a);
        float r1 = R * 0.885f;
        float r2 = (i % 5 == 0) ? R * 0.81f : R * 0.845f;

        if(i % 5 == 0){
            glColor3fv(th.tickHour);   // hour tick color
            glLineWidth(3.6f);
        }else{
            glColor3fv(th.tick);       // minute tick color
            glLineWidth(1.8f);
    }

    glBegin(GL_LINES);
    glVertex2f(cx + r1 * c, cy + r1 * s);
    glVertex2f(cx + r2 * c, cy + r2 * s);
    glEnd();
}
    // ----- number  -----
    for (int n = 1; n <= 12; ++n) {
        float a = angleCW(n / 12.0f);
        float r = R * 0.72f;
        float x = cx + r * std::cos(a);
        float y = cy + r * std::sin(a)  -10.0f;

        glColor3fv(th.numeral);
        drawStrokeCentered(x, y - 6, roman12(n), R * 0.12f, 3.5f);
    }
}

// ---- time / motion ----
struct TAngles{ double h,m,s; };
TAngles nowAngles(){
    using namespace std::chrono;
    auto tp = system_clock::now();
    std::time_t tt = system_clock::to_time_t(tp);
    std::tm* lt = std::localtime(&tt);
    double frac = duration<double>(tp - system_clock::from_time_t(std::mktime(lt))).count();

    double S = lt->tm_sec + frac;
    double M = lt->tm_min + S/60.0;
    double H = (lt->tm_hour % 12) + M/60.0;

    return { angleCW(H/12.0), angleCW(M/60.0), angleCW(S/60.0) };
}


// ---- hands ----
void triangularHand3D(float cx,float cy,float len,float tail,float baseW,float angle, const float cLight[3], const float cDark[3]){
    float s = std::sin(angle), c = std::cos(angle);
    float nx = -s, ny =  c;
    float fx = cx + len*c,  fy = cy + len*s;
    float bx = cx - tail*c, by = cy - tail*s;
    float b1x = cx + nx*(baseW*0.5f), b1y = cy + ny*(baseW*0.5f);
    float b2x = cx - nx*(baseW*0.5f), b2y = cy - ny*(baseW*0.5f);

    glBegin(GL_TRIANGLE_FAN);
      glColor3fv(cLight); glVertex2f(fx,fy);
      glColor3fv(cDark ); glVertex2f(b2x,b2y);
      glColor3fv(cDark ); glVertex2f(bx,by);
      glColor3fv(cLight); glVertex2f(b1x,b1y);
    glEnd();
}


void drawHands(float cx,float cy,float R){
    auto A = nowAngles();

    // HOUR: beveled metallic
    triangularHand3D(cx,cy, R*0.46f, R*0.070f, 22.0f, (float)A.h, th.hrLight, th.hrDark);

    // MINUTE: beveled metallic
    triangularHand3D(cx,cy, R*0.68f, R*0.070f, 16.0f, (float)A.m, th.minLight, th.minDark);

    // SECOND:
    glColor3fv(th.second);
    glLineWidth(1.6f);
    glBegin(GL_LINES);
      glVertex2f(cx,cy);
      glVertex2f(cx + R*0.74f*std::cos(A.s), cy + R*0.74f*std::sin(A.s));
    glEnd();
    glBegin(GL_LINES);
      glVertex2f(cx,cy);
      glVertex2f(cx - R*0.12f*std::cos(A.s), cy - R*0.12f*std::sin(A.s));
    glEnd();

    radialDisc(cx, cy, 8.0f, th.hands, th.hands, 32);
    radialDisc(cx, cy, 3.5f, th.second, th.second, 20);
}

// ---- pendulum ----
double pendulumAngle(){
    using namespace std::chrono;
    static auto t0 = high_resolution_clock::now();
    double t = duration<double>(high_resolution_clock::now()-t0).count();
    double period = 2.0, amp = 14.0*PI/180.0; // ≈ ±14°
    return amp * std::sin(2*PI*t/period);
}

void drawPendulum(float cx,float cy,float R){
    float pivotX = cx, pivotY = cy - R*0.15f;
    float L = R*0.7f;
    float a = (float)pendulumAngle();

    // bob center
    float bobX = pivotX + L*std::sin(a);
    float bobY = pivotY - L*std::cos(a);

    // geometry
    float dx = bobX - pivotX, dy = bobY - pivotY;
    float len = std::sqrt(dx*dx + dy*dy);
    float ux = dx/len,  uy = dy/len;          // along-rod unit
    float nx = -uy,     ny = ux;              // normal unit

    float gap    = 4.0f;          // half thickness between the two lines
    float rOuter = R*0.060f;      // bob outer radius (matches ring)

    // end point on the OUTER RING
    float endX = bobX - rOuter*ux;
    float endY = bobY - rOuter*uy;

    // rod: two parallel lines ending at the ring
    glColor3fv(th.rod);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
      glVertex2f(pivotX + nx*gap, pivotY + ny*gap);
      glVertex2f(endX   + nx*gap, endY   + ny*gap);
      glVertex2f(pivotX - nx*gap, pivotY - ny*gap);
      glVertex2f(endX   - nx*gap, endY   - ny*gap);
    glEnd();

    // bob: ring + inner disc (Option 2)
    radialRing(bobX,bobY, R*0.040f, R*0.060f, th.primOut, th.primIn, 64);
    radialDisc (bobX,bobY, R*0.028f,          th.primIn,  th.primOut, 48);
}


void display(){
    glClearColor(th.bg[0],th.bg[1],th.bg[2],th.bg[3]);
    glClear(GL_COLOR_BUFFER_BIT);

    float cx=0, cy=0;
    float R = 0.9f * ( (winW<winH?winW:winH) * 0.5f );

    maybeBeep();

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glOrtho(-winW*0.5f, winW*0.5f, -winH*0.5f, winH*0.5f, -1, 1);
    drawFace(cx,cy,R);

    glColor3fv(th.text);
    drawStrokeCentered(cx, cy - R*0.42f, "UAP", R*0.22f /*height*/, 2.0f);
    drawStrokeCentered(cx, cy + R*0.25f, "Computer Graphics", R*0.05f /*height*/, 1.5f);
    drawStrokeCentered(cx, cy + R*0.32f, "CSE-426", R*0.06f /*height*/, 1.5f);

    drawPendulum(cx,cy+ R*0.13f,R);
    drawHands(cx,cy ,R);

    glutSwapBuffers();
}
void reshape(int w,int h){
    winW=w;
    winH=h;
    glViewport(0,0,w,h);
}

void timer(int){
    glutPostRedisplay();
    glutTimerFunc(16,timer,0);
}

int main(int argc,char**argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_MULTISAMPLE);
    glutInitWindowSize(winW,winH);
    glutCreateWindow("Analog Clock");
    glEnable(GL_LINE_SMOOTH); glHint(GL_LINE_SMOOTH_HINT,GL_NICEST);
    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutTimerFunc(0,timer,0);
    glutMainLoop();
    return 0;
}
