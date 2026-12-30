/* gl.c: 3D. The first four scenes use only what every chip from the Rage 128 and the GeForce2 on can do (OpenGL 1.3), the last one the small programs of its own that a chip
 * runs from the Radeon 9500 and the GeForce FX on (OpenGL 2). The picture is always 640 x 480, whatever the screen has. After each scene one picture with known colours is
 * drawn and read back. Only drawing is timed, not the wait for the screen.   GPL-2.0-or-later. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glx.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "run.h"
#define CLAMP(v, a, b) ((v) < (a) ? (a) : (v) > (b) ? (b) : (v))
enum { W = 640, H = 480, T = 256, RING = 64, TUBE = 32, SENT = 512 };
static Display *x; static Window win; static GLuint wood, glow, bumps, ring, program, sheet; static unsigned *sent;

static int is(int px, int py, int r, int g, int b, int off)
{
	unsigned char p[4] = { 0 }; glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(px, py, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p); if (abs(p[0] - r) <= off && abs(p[1] - g) <= off && abs(p[2] - b) <= off) return 1;
	fprintf(stderr, "at %d,%d: %d %d %d, not %d %d %d\n", px, py, p[0], p[1], p[2], r, g, b); return 0;
}
static void flat(void) { glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, W, 0, H, -1, 1); glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_BLEND); glColor4f(1, 1, 1, 1); }
static void units(int n) { glActiveTexture(GL_TEXTURE1); (n > 1 ? glEnable : glDisable)(GL_TEXTURE_2D); glActiveTexture(GL_TEXTURE0); (n > 0 ? glEnable : glDisable)(GL_TEXTURE_2D); }
static void quad(double turn, double zoom)	/* the whole window, with its two pictures turned and sized */
{
	static const float at[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } }; double c = cos(turn) * zoom, s = sin(turn) * zoom; int i; glBegin(GL_QUADS);
	for (i = 0; i < 4; i++) { double u = at[i][0] - .5, v = (at[i][1] - .5) * H / W; glTexCoord2f(u * c - v * s + .5, u * s + v * c + .5); glMultiTexCoord2f(GL_TEXTURE1, at[i][0] * 2, at[i][1] * 2); glVertex2f(at[i][0] * W, at[i][1] * H); } glEnd();
}
static GLuint picture(const unsigned char *rgba, int n) { GLuint t; int l = 0; unsigned char *a = malloc(n * n * 4); glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); memcpy(a, rgba, n * n * 4);
	for (;; l++, n /= 2) { int i, y; glTexImage2D(GL_TEXTURE_2D, l, GL_RGBA, n, n, 0, GL_RGBA, GL_UNSIGNED_BYTE, a); if (n == 1) break; for (y = 0; y < n / 2; y++) for (i = 0; i < n / 2 * 4; i++) { int p = i / 4 * 8 + i % 4, q = y * 2 * n * 4; a[y * (n / 2) * 4 + i] = (a[q + p] + a[q + p + 4] + a[q + n * 4 + p] + a[q + n * 4 + p + 4]) / 4; } }	/* (the smaller sizes: GL 1.3 has no word for them) */
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); free(a); return t; }
static GLuint plain(int r, int g, int b, int a) { unsigned char p[16 * 16 * 4]; int i; for (i = 0; i < 256; i++) { p[i * 4] = r; p[i * 4 + 1] = g; p[i * 4 + 2] = b; p[i * 4 + 3] = a; } return picture(p, 16); }

/* the scenes: N times the work in the picture at TIME */
static void solids(int n, double t)	/* lit rings, turning */
{
	int i; static const float light[4] = { .4, .6, 1, 0 }, second[4] = { -1, -.3, .5, 0 }, dim[4] = { .5, .4, .7, 1 }; units(0); glClearColor(.04, .04, .07, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glMatrixMode(GL_PROJECTION); glLoadIdentity(); glFrustum(-.8, .8, -.6, .6, 1.5, 40); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
	glLightfv(GL_LIGHT0, GL_POSITION, light); glLightfv(GL_LIGHT1, GL_POSITION, second); glLightfv(GL_LIGHT1, GL_DIFFUSE, dim); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1); glEnable(GL_LIGHTING); glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	for (i = 0; i < n; i++) { double a = i * 2.39996, r = n > 1 ? 1.1 + .45 * sqrt(i) : 0; glPushMatrix(); glTranslatef(cos(a + t * .3) * r, sin(a + t * .3) * r * .8, -8 - i % 7); glRotatef(t * 60 + i * 40, .5, 1, .2); glColor3f(.5 + .5 * cos(i), .5 + .5 * cos(i + 2.1), .5 + .5 * cos(i + 4.2)); glCallList(ring); glPopMatrix(); }
	glDisable(GL_LIGHTING); glDisable(GL_COLOR_MATERIAL);
}
static void textured(int n, double t) { int i; flat(); units(2); glBindTexture(GL_TEXTURE_2D, wood); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, glow); glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); glActiveTexture(GL_TEXTURE0); for (i = 0; i < n; i++) quad(t * .4 + (n - 1 - i) * .1, 2.2 + sin(t)); }
static void seethrough(int n, double t) { int i; flat(); units(1); glBindTexture(GL_TEXTURE_2D, glow); glClearColor(.04, .04, .07, 1); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); for (i = 0; i < n; i++) { glColor4f(.5 + .5 * cos(i), .5 + .5 * cos(i + 2.1), .5 + .5 * cos(i + 4.2), .25); quad(t * .2 + i, 1.5 + i % 4); } }
static void carried(int n, double t) { int i; flat(); units(1); glBindTexture(GL_TEXTURE_2D, sheet); for (i = 0; i < n; i++) { sent[i * 997 % (SENT * SENT)] ^= 0xffffff; glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, SENT, SENT, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, sent); glEnable(GL_SCISSOR_TEST); glScissor(W / 2 - 48, H / 2 - 48, 96, 96); quad(0, 1); glDisable(GL_SCISSOR_TEST); } }	/* (only a little of it is drawn: it's the way there that counts) */
static void relief(int n, double t) { int i; flat(); units(2); glUseProgram(program); glUniform1i(glGetUniformLocation(program, "colour"), 0); glUniform1i(glGetUniformLocation(program, "bumps"), 1); glBindTexture(GL_TEXTURE_2D, wood); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bumps); glActiveTexture(GL_TEXTURE0); for (i = 0; i < n; i++) { glUniform3f(glGetUniformLocation(program, "lamp"), .5 + .4 * cos(t + (n - 1 - i) * .1), .5 + .4 * sin(t * 1.3), .25); quad(0, 1); } glUseProgram(0); }

static void strip(double part) { int h = H * part + .5; if (part < 1) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST); glScissor(0, (H - h) / 2, W, h); }
static double once(void (*scene)(int, double), int n, double at) { double t; glFinish(); t = now(); scene(n, at); glFinish(); t = now() - t; glXSwapBuffers(x, win); return t; }
static double run(void (*scene)(int, double), int whole)	/* how often a second its work is done: as many times in one picture as takes a while, for four seconds. Unless WHOLE, a chip or a processor that is very slow only draws a strip of the picture */
{
	int n = 1; double t, all = 0, from, part = whole ? 1 : 1 / 48., done = 0; strip(part); once(scene, 1, 1); t = once(scene, 1, 1);
	if (part < 1) { part = t < .002 ? 1 : CLAMP(part * .1 / t, part, 1); strip(part); t = once(scene, 1, 1); }
	while (t < .05 && n < 4096) { n = t < .005 ? n * 4 : n * .07 / t + 1; if (n > 4096) n = 4096; t = once(scene, n, 1); }
	if (t > .12 && n > 1) { n = n * .07 / t; if (!n) n = 1; }
	for (from = now(); now() - from < 4; done += n * part) all += once(scene, n, now() - from);
	glDisable(GL_SCISSOR_TEST); return done / all;
}
static void tidy(void) { GLenum e, first = 0; while ((e = glGetError())) if (!first) first = e; if (first) fprintf(stderr, "GL error 0x%x\n", first); }
static int make_program(void)
{
	static const char *const vs = "varying vec2 a, b; varying vec2 place; void main() { a = gl_MultiTexCoord0.xy; b = gl_MultiTexCoord1.xy; place = gl_Vertex.xy / vec2(640.0, 480.0); gl_Position = ftransform(); }",
		*const fs = "uniform sampler2D colour, bumps; uniform vec3 lamp; varying vec2 a, b, place; void main() { vec3 n = normalize(texture2D(bumps, b).xyz * 2.0 - 1.0), l = vec3(lamp.xy - place, lamp.z); float far = dot(l, l); l = normalize(l); float d = max(dot(n, l), 0.0), s = max(dot(n, normalize(l + vec3(0.0, 0.0, 1.0))), 0.0); s *= s; s *= s; s *= s; s *= s; gl_FragColor = vec4(texture2D(colour, a).rgb * (0.1 + d * 0.9) / (0.7 + far * 1.5) + s * 0.4, 1.0); }";
	GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); GLint ok = 0; char why[400] = ""; glShaderSource(v, 1, (const char **)&vs, NULL); glShaderSource(f, 1, (const char **)&fs, NULL); glCompileShader(v); glCompileShader(f);
	program = glCreateProgram(); glAttachShader(program, v); glAttachShader(program, f); glLinkProgram(program); glGetProgramiv(program, GL_LINK_STATUS, &ok); if (!ok) { glGetProgramInfoLog(program, sizeof why, NULL, why); fprintf(stderr, "%s\n", why); } return ok;
}
static void make_things(void)
{
	unsigned char *p = malloc(T * T * 4); int i, y, k; for (y = 0; y < T; y++) for (i = 0; i < T; i++) { double r = hypot(i - 128 + 20 * sin(y * .0245), (y - 128) * .3), v = .6 + .4 * sin(r * .9); unsigned char *o = p + (y * T + i) * 4; o[0] = 120 + 120 * v; o[1] = 70 + 90 * v; o[2] = 40 + 40 * v; o[3] = 255; } wood = picture(p, T);
	for (y = 0; y < T; y++) for (i = 0; i < T; i++) { double r = hypot(i - 128, y - 128) / 128, v = r < 1 ? 1 - r * r : 0; unsigned char *o = p + (y * T + i) * 4; o[0] = 90 + 165 * v; o[1] = 100 + 155 * v; o[2] = 140 + 115 * v; o[3] = 255 * v; } glow = picture(p, T);
	for (y = 0; y < T; y++) for (i = 0; i < T; i++) { double u = cos(i * M_PI / 16) * .5, v = cos(y * M_PI / 16) * .5, l = sqrt(u * u + v * v + 1); unsigned char *o = p + (y * T + i) * 4; o[0] = 127.5 + 127.5 * u / l; o[1] = 127.5 + 127.5 * v / l; o[2] = 127.5 + 127.5 / l; o[3] = 255; } bumps = picture(p, T); free(p);
	sent = malloc(SENT * SENT * 4); for (i = 0; i < SENT * SENT; i++) sent[i] = 0xff000000u | (i % SENT / 2) << 16 | (i / SENT / 2) << 8 | 120; glGenTextures(1, &sheet); glBindTexture(GL_TEXTURE_2D, sheet); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, SENT, SENT, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, sent); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	ring = glGenLists(1); glNewList(ring, GL_COMPILE); for (i = 0; i < RING; i++) { glBegin(GL_TRIANGLE_STRIP); for (y = 0; y <= TUBE; y++) for (k = 1; k >= 0; k--) { double a = (i + k) * 2 * M_PI / RING, b = y * 2 * M_PI / TUBE; glNormal3f(cos(a) * cos(b), sin(a) * cos(b), sin(b)); glVertex3f(cos(a) * (1 + .4 * cos(b)), sin(a) * (1 + .4 * cos(b)), .4 * sin(b)); } glEnd(); } glEndList();
}
void gl_tests(void)
{
	static int want[] = { GLX_RGBA, GLX_DOUBLEBUFFER, GLX_RED_SIZE, 4, GLX_GREEN_SIZE, 4, GLX_BLUE_SIZE, 4, GLX_DEPTH_SIZE, 16, None }; static const char *const names[] = { "shapes", "textures", "glass", "carry", "light" }; XVisualInfo *v; GLXContext c; XSetWindowAttributes a; XEvent e; int s, i, bad, major = 0, two = 0, ev, er; GLuint one; const char *why = NULL, *name;
	setenv("vblank_mode", "0", 1); x = XOpenDisplay(NULL); if (!x) why = "there is no screen"; else if (!glXQueryExtension(x, &er, &ev)) why = "3D is switched off in this start-up"; else if (!(v = glXChooseVisual(x, s = DefaultScreen(x), want))) why = "this screen has no 3D"; else if (!(c = glXCreateContext(x, v, NULL, True))) why = "3D doesn't start";
	if (why) { for (i = 0; i < 5; i++) skip(names[i], why); return; }
	a.override_redirect = True; a.colormap = XCreateColormap(x, RootWindow(x, s), v->visual, AllocNone); a.border_pixel = 0; a.background_pixel = 0; a.event_mask = ExposureMask; win = XCreateWindow(x, RootWindow(x, s), (DisplayWidth(x, s) - W) / 2, (DisplayHeight(x, s) - H) / 2, W, H, 0, v->depth, InputOutput, v->visual, CWOverrideRedirect | CWColormap | CWBorderPixel | CWBackPixel | CWEventMask, &a); XMapRaised(x, win); XWindowEvent(x, win, ExposureMask, &e);
	if (!glXMakeCurrent(x, win, c)) { for (i = 0; i < 5; i++) skip(names[i], "3D doesn't start"); return; }
	name = (const char *)glGetString(GL_RENDERER); info("renderer", name ? name : "?"); name = (const char *)glGetString(GL_VERSION); info("opengl", name ? name : "?"); if (name) sscanf(name, "%d.%d", &major, &i); if (major == 1 && i < 3) { for (i = 0; i < 5; i++) skip(names[i], "this chip's driver is older than OpenGL 1.3"); return; }
	glGetIntegerv(GL_MAX_TEXTURE_UNITS, &two); if (two < 2) { for (i = 0; i < 5; i++) skip(names[i], "it can't put two pictures on one surface"); return; }
	glViewport(0, 0, W, H); glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); make_things(); tidy();

	at("shapes"); got("shapes", run(solids, 1) * RING * TUBE * 2 / 1e6); { static const float front[4] = { 0, 0, 1, 0 }, zero[4] = { 0, 0, 0, 1 }, full[4] = { 1, 1, 1, 1 }; flat(); units(0); glClearColor(0, 0, 1, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glDisable(GL_LIGHT1); glLightfv(GL_LIGHT0, GL_POSITION, front); glLightfv(GL_LIGHT0, GL_AMBIENT, zero); glLightModelfv(GL_LIGHT_MODEL_AMBIENT, zero); glLightfv(GL_LIGHT0, GL_DIFFUSE, full); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_COLOR_MATERIAL);
		glColor3f(1, .5, .25); glBegin(GL_TRIANGLES); glNormal3f(0, 0, 1); glVertex2f(100, 100); glVertex2f(500, 100); glVertex2f(300, 400); glNormal3f(0, .8660254, .5); glVertex2f(0, 0); glVertex2f(90, 0); glVertex2f(0, 90); glEnd(); bad = !is(300, 200, 255, 128, 64, 10) || !is(20, 20, 128, 64, 32, 10) || !is(600, 400, 0, 0, 255, 6); glDisable(GL_LIGHTING); glDisable(GL_COLOR_MATERIAL); } if (bad) wrong("shapes", "lit shapes have the wrong colour or place"); tidy();
	at("textures"); got("textures", run(textured, 0) * W * H / 1e6); flat(); units(2); one = plain(200, 100, 40, 255); glActiveTexture(GL_TEXTURE1); plain(128, 255, 128, 255); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, one); quad(0, 1); bad = !is(320, 240, 100, 100, 20, 10) || !is(5, 5, 100, 100, 20, 10); if (bad) wrong("textures", "pictures on surfaces have the wrong colour"); tidy();
	at("glass"); got("glass", run(seethrough, 0) * W * H / 1e6); flat(); units(1); glClearColor(0, 0, 1, 1); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_BLEND); plain(255, 0, 0, 128); quad(0, 1); bad = !is(320, 240, 128, 0, 127, 10); if (bad) wrong("glass", "see-through surfaces have the wrong colour"); tidy();
	at("carry"); got("carry", run(carried, 1) * SENT * SENT * 4 / 1e6); for (i = 0; i < SENT * SENT; i++) sent[i] = 0xffc86428; carried(1, 0); bad = !is(300, 230, 200, 100, 40, 10); if (bad) wrong("carry", "pictures sent to the chip arrive with the wrong colour"); tidy();
	if (major < 2) skip("light", "this chip can't run programs of its own (OpenGL 2)"); else if (!make_program()) wrong("light", "the chip's driver can't translate the program"); else { at("light"); got("light", run(relief, 0) * W * H / 1e6); flat(); one = plain(200, 100, 40, 255); glActiveTexture(GL_TEXTURE1); i = plain(128, 128, 255, 255); glActiveTexture(GL_TEXTURE0); wood = one; bumps = i; glClear(GL_COLOR_BUFFER_BIT); { units(2); glUseProgram(program); glUniform3f(glGetUniformLocation(program, "lamp"), .5, .5, .5); glBindTexture(GL_TEXTURE_2D, one); quad(0, 1); glUseProgram(0); } bad = !is(320, 240, 255, 199, 140, 14); if (bad) wrong("light", "light on a rough surface has the wrong colour"); tidy(); }
	glXMakeCurrent(x, None, NULL); glXDestroyContext(x, c); XDestroyWindow(x, win); XCloseDisplay(x);
}
