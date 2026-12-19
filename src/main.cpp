#include "lib/readF.h"
#include <algorithm>
#include <iostream>
#include <vector>
#include "raylib.h"
#include <math.h>
using namespace std;
#define db double

pipe sectionAt(const vector<pipe> &pts, double x) { //approximate point between given point for better calcution fr "_"
  for (size_t i = 0; i + 1 < pts.size(); i++) {
    if (x <= pts[i + 1].p) {                       
      double t = (x - pts[i].p) / (pts[i + 1].p - pts[i].p);
      t = t * t * (3 - 2 * t);
      return { pts[i].a + t * (pts[i + 1].a - pts[i].a),
               pts[i].h + t * (pts[i + 1].h - pts[i].h),
               x };
    }
  }
  return pts.back();
}

db FlowRate(const vector<pipe> &pts){
 return pts.front().a * inlet_v;  // area(m^2) * velocity(m/s) = m^3/s
}

db velocityAt(const vector<pipe> &pts,db Q,double x){
  return Q/sectionAt(pts,x).a;
}

db pressureAt(const vector<pipe> &pts,db Q,db x){
  pipe s = sectionAt(pts, x);
  double v = Q / s.a;
  return inlet_p + 0.5 * d * (inlet_v * inlet_v - v * v)  //bernoulli boi: P(inlet_p)+1/2*ρ(d)^2+ρgh ###### (ρ!=p) I swear to god #######
                 + d * g * (pts.front().h - s.h);    
}

double lowestPressure(const vector<pipe> &pts, double Q, double &atX,double dx = 0.05) {
  double low = pressureAt(pts, Q, 0);
  atX = 0;
  for (double x = dx; x <= lSys; x += dx) {
    double P = pressureAt(pts, Q, x);
    if (P < low) { low = P; atX = x; }
  }
  return low;
}

double highestPressure(const vector<pipe> &pts, double Q, double dx = 0.05) {
  double high = pressureAt(pts, Q, 0);
  for (double x = dx; x <= lSys; x += dx)
    high = max(high, pressureAt(pts, Q, x));
  return high;
}

// pressure colour: t = 0 is blue (low), 0.5 is light grey, 1 is red (high)
Color heat(double t) {
  t = max(0.0, min(1.0, t));
  Color lo{40, 90, 230, 255}, mid{235, 235, 235, 255}, hi{230, 50, 40, 255};
  Color a = t < 0.5 ? lo : mid, b = t < 0.5 ? mid : hi;
  double u = t < 0.5 ? t * 2 : (t - 0.5) * 2;
  return Color{(unsigned char)(a.r + u * (b.r - a.r)),
               (unsigned char)(a.g + u * (b.g - a.g)),
               (unsigned char)(a.b + u * (b.b - a.b)), 255};
}

struct Particle {
  double x; // position along the pipe (m)
  float f;  // where it sits across the pipe: -1 = bottom edge, 1 = top edge
};

int main() {
  //window setting
  const int W = 1000, H = 520;
  const float marginX = 60, marginY = 80;
  const float maxThick = 44;
  const int N = 200;
  vector<pipe> pipes;                       
  
  if (!readConfig("config.txt", pipes))     
    return 1;                               

  double Q = FlowRate(pipes);
  double atX;
  double low = lowestPressure(pipes, Q, atX);
  double high = highestPressure(pipes, Q);

  double hmin = pipes[0].h, hmax = pipes[0].h, amax = pipes[0].a;
  for (const pipe &s : pipes) {
    hmin = min(hmin, s.h);
    hmax = max(hmax, s.h);
    amax = max(amax, s.a);
  }
  if (mode == "tank") {
    hmin = min(hmin, 0.0);
    hmax = max(hmax, 0.0);
  }
  if (hmax - hmin < 1.0)
    hmax = hmin + 1.0;
  
  //m -> pixel
  float pxX = (W - 2 * marginX) / lSys;
  float pxY = (H - 2 * marginY) / (hmax - hmin);
  auto sx = [&](double x) { return marginX + (float)x * pxX; };
  auto sy = [&](double h) { return marginY + (float)(hmax - h) * pxY; };
  
  double maxDiam = 2 * sqrt(amax / PI);
  auto halfThick = [&](double a) {
    return (float)(2 * sqrt(a / PI) / maxDiam * maxThick / 2);
  };

  //rendering
  InitWindow(W, H, "Bernoulli");
  SetTargetFPS(60);

  // everything that never changes is drawn ONCE into a texture
  RenderTexture2D scene = LoadRenderTexture(W, H);
  BeginTextureMode(scene);
  ClearBackground(RAYWHITE);

  // height scale: ticks, labels and light grid lines every "step" metres
  double step = 1;
  for (double c : {0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0}) {
    step = c;
    if ((hmax - hmin) / c <= 12) break; // at most about 12 ticks
  }
  DrawLine(48, (int)sy(hmax), 48, (int)sy(hmin), DARKGRAY);
  for (double h = ceil(hmin / step) * step; h <= hmax + 1e-9; h += step) {
    int y = (int)sy(h);
    DrawLine(48, y, (int)sx(lSys), y, Color{220, 220, 220, 255}); // grid line
    DrawLine(42, y, 48, y, DARKGRAY);                             // tick
    const char *label = TextFormat("%g", h);
    DrawText(label, 38 - MeasureText(label, 12), y - 6, 12, DARKGRAY);
  }
  DrawText("height (m)", 4, H - 22, 12, DARKGRAY);

  if (mode == "tank") { // water level
    DrawLine(0, (int)sy(0), W, (int)sy(0), GRAY);
    DrawText("water level", W - 110, (int)sy(0) - 18, 14, GRAY);
  }

  // the pipe: N small quads from x = 0 to x = lSys
  for (int i = 0; i < N; i++) {
    double x0 = lSys * i / N, x1 = lSys * (i + 1) / N;
    pipe a = sectionAt(pipes, x0), b = sectionAt(pipes, x1);
    float t0 = halfThick(a.a), t1 = halfThick(b.a);

    // colour of this slice from the pressure at its middle
    double P = pressureAt(pipes, Q, (x0 + x1) / 2);
    double u = high > low ? (P - low) / (high - low) : 0.5;
    Color col = heat(u);

    Vector2 A{sx(x0), sy(a.h) - t0}; // top left
    Vector2 B{sx(x0), sy(a.h) + t0}; // bottom left
    Vector2 C{sx(x1), sy(b.h) + t1}; // bottom right
    Vector2 D{sx(x1), sy(b.h) - t1}; // top right
    DrawTriangle(A, B, C, col);
    DrawTriangle(A, C, D, col);
    DrawLineEx(A, D, 2, DARKGRAY);
    DrawLineEx(B, C, 2, DARKGRAY);
  }

  // the config points
  for (const pipe &s : pipes)
    DrawCircle((int)sx(s.p), (int)sy(s.h), 4, BLACK);

  DrawText(TextFormat("mode: %s   length: %.1f m", mode.c_str(), lSys), 20, 15,
           20, DARKGRAY);
  DrawText(TextFormat("Q = %.4f m^3/s", Q), 20, 42, 18, DARKGRAY);

  // colour bar: red = high pressure, blue = low pressure
  int bx = W - 50, by = 70, bh = 160;
  DrawRectangleGradientV(bx, by, 18, bh / 2, heat(1.0), heat(0.5));
  DrawRectangleGradientV(bx, by + bh / 2, 18, bh / 2, heat(0.5), heat(0.0));
  DrawRectangleLines(bx, by, 18, bh, DARKGRAY);
  DrawText(TextFormat("%.1f kPa", high / 1000), bx - 62, by - 18, 14, DARKGRAY);
  DrawText(TextFormat("%.1f kPa", low / 1000), bx - 62, by + bh + 4, 14,
           DARKGRAY);
  EndTextureMode();

  // particles: random start along the pipe and across its width
  vector<Particle> parts(150);
  for (Particle &p : parts) {
    p.x = lSys * GetRandomValue(0, 1000) / 1000.0;
    p.f = GetRandomValue(-800, 800) / 1000.0f;
  }
  float timeScale = 1.0f; // 1.0 = real time
  bool paused = false;

  while (!WindowShouldClose()) {
    // input
    if (IsKeyPressed(KEY_SPACE)) paused = !paused;
    if (IsKeyPressed(KEY_UP)) timeScale *= 1.25f;
    if (IsKeyPressed(KEY_DOWN)) timeScale /= 1.25f;

    // move the particles: distance = speed at their position * time
    float dt = GetFrameTime();
    if (!paused)
      for (Particle &p : parts) {
        p.x += velocityAt(pipes, Q, p.x) * dt * timeScale;
        if (p.x > lSys) p.x -= lSys; // back to the start of the pipe
      }

    BeginDrawing();
    ClearBackground(RAYWHITE);

    // the saved picture (the texture is upside down, so the height is negative)
    DrawTextureRec(scene.texture, Rectangle{0, 0, (float)W, -(float)H},
                   Vector2{0, 0}, WHITE);

    // the particles
    for (const Particle &p : parts) {
      pipe s = sectionAt(pipes, p.x);
      int px = (int)sx(p.x);
      int py = (int)(sy(s.h) + p.f * halfThick(s.a));
      DrawCircle(px, py, 4, DARKGRAY);
      DrawCircle(px, py, 3, WHITE);
    }

    DrawText(TextFormat("speed x%.2f %s  (UP/DOWN: speed, SPACE: pause)",
                        timeScale, paused ? "[paused]" : ""),
             20, 66, 16, DARKGRAY);
    DrawFPS(W - 100, H - 24);
    EndDrawing();
  }

  UnloadRenderTexture(scene);
  CloseWindow();
}

