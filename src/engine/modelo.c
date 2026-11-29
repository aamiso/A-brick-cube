// Cargador de modelos .obj (ver modelo.h)
#include "engine/modelo.h"
#include <vitaGL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ARCHIVO (4 * 1024 * 1024)
#define MAX_MATERIALES 64
#define MAX_ESQUINAS 32           // esquinas por cara (polígonos grandes se parten en abanico)

typedef struct { char nombre[48]; float kd[3]; } Material;
typedef struct { float *d; int n, cap; } Lista;   // lista de floats de 3 en 3

static char *leer_archivo(const char *ruta, long *tam) {
    FILE *f = fopen(ruta, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long t = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (t <= 0 || t > MAX_ARCHIVO) { fclose(f); return NULL; }
    char *b = (char *)malloc((size_t)t + 1);
    if (!b) { fclose(f); return NULL; }
    size_t n = fread(b, 1, (size_t)t, f);
    fclose(f);
    b[n] = 0;
    if (tam) *tam = (long)n;
    return b;
}

static int lista_poner(Lista *l, float a, float b, float c) {
    if (l->n + 1 > l->cap) {
        int nc = l->cap ? l->cap * 2 : 1024;
        float *d = (float *)realloc(l->d, (size_t)nc * 3 * sizeof(float));
        if (!d) return 0;
        l->d = d; l->cap = nc;
    }
    l->d[l->n * 3] = a; l->d[l->n * 3 + 1] = b; l->d[l->n * 3 + 2] = c;
    l->n++;
    return 1;
}

// Siguiente línea: la corta con '\0' y devuelve dónde empieza la siguiente
static char *siguiente_linea(char *s) {
    while (*s && *s != '\n' && *s != '\r') s++;
    if (!*s) return s;
    *s++ = 0;
    while (*s == '\n' || *s == '\r') s++;
    return s;
}

static char *saltar_espacios(char *s) { while (*s == ' ' || *s == '\t') s++; return s; }

static void quitar_final(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = 0;
}

// Lee un .mtl (solo newmtl y Kd)
static int leer_mtl(const char *ruta, Material *mats, int n) {
    char *texto = leer_archivo(ruta, NULL);
    if (!texto) return n;
    char *s = texto;
    while (*s) {
        char *lin = s; s = siguiente_linea(s);
        lin = saltar_espacios(lin);
        if (!strncmp(lin, "newmtl", 6) && (lin[6] == ' ' || lin[6] == '\t')) {
            if (n >= MAX_MATERIALES) break;
            char *nom = saltar_espacios(lin + 6);
            quitar_final(nom);
            snprintf(mats[n].nombre, sizeof(mats[n].nombre), "%s", nom);
            mats[n].kd[0] = mats[n].kd[1] = mats[n].kd[2] = 0.8f;
            n++;
        } else if (lin[0] == 'K' && lin[1] == 'd' && n > 0) {
            sscanf(lin + 2, "%f %f %f", &mats[n - 1].kd[0], &mats[n - 1].kd[1], &mats[n - 1].kd[2]);
        }
    }
    free(texto);
    return n;
}

// Índice de .obj (1 = primero, -1 = último) a índice de lista (0..n-1), -1 si no vale
static int indice(int i, int n) {
    if (i > 0) return i - 1 < n ? i - 1 : -1;
    if (i < 0) return n + i >= 0 ? n + i : -1;
    return -1;
}

// Brillo según hacia dónde mira la superficie (luz desde arriba, un poco de frente)
static void sombrear(const float *nrm, const float *kd, float *out) {
    static const float L[3] = {0.35f, 0.85f, 0.40f};
    float len = sqrtf(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]);
    float d = 0.0f;
    if (len > 1e-6f) d = (nrm[0] * L[0] + nrm[1] * L[1] + nrm[2] * L[2]) / (len * 1.0315f);
    if (d < 0.0f) d = 0.0f;
    float b = 0.58f + 0.42f * d;
    out[0] = kd[0] * b; out[1] = kd[1] * b; out[2] = kd[2] * b;
}

int modelo_cargar_obj(Modelo *mo, const char *ruta, float escala) {
    memset(mo, 0, sizeof(*mo));
    malla_iniciar(&mo->malla);
    char *texto = leer_archivo(ruta, NULL);
    if (!texto) return 0;

    Lista v = {0}, vn = {0};
    Material mats[MAX_MATERIALES];
    int nmat = 0;
    float kd_actual[3] = {0.8f, 0.8f, 0.8f};

    // carpeta del .obj (para encontrar el .mtl)
    char carpeta[256];
    snprintf(carpeta, sizeof(carpeta), "%s", ruta);
    char *barra = strrchr(carpeta, '/');
    if (barra) barra[1] = 0; else carpeta[0] = 0;

    // Primera vuelta: posiciones, normales y materiales.
    // Las caras se guardan como triángulos ya sombreados en una lista temporal.
    Lista tri_p = {0}, tri_c = {0};
    char *s = texto;
    while (*s) {
        char *lin = s; s = siguiente_linea(s);
        lin = saltar_espacios(lin);
        if (lin[0] == 'v' && lin[1] == ' ') {
            float x = 0, y = 0, z = 0; sscanf(lin + 2, "%f %f %f", &x, &y, &z);
            lista_poner(&v, x, y, z);
        } else if (lin[0] == 'v' && lin[1] == 'n' && lin[2] == ' ') {
            float x = 0, y = 1, z = 0; sscanf(lin + 3, "%f %f %f", &x, &y, &z);
            lista_poner(&vn, x, y, z);
        } else if (!strncmp(lin, "mtllib", 6)) {
            char *nom = saltar_espacios(lin + 6); quitar_final(nom);
            char rm[320]; snprintf(rm, sizeof(rm), "%s%s", carpeta, nom);
            nmat = leer_mtl(rm, mats, nmat);
        } else if (!strncmp(lin, "usemtl", 6)) {
            char *nom = saltar_espacios(lin + 6); quitar_final(nom);
            kd_actual[0] = kd_actual[1] = kd_actual[2] = 0.8f;
            for (int i = 0; i < nmat; i++)
                if (!strcmp(mats[i].nombre, nom)) { memcpy(kd_actual, mats[i].kd, sizeof(kd_actual)); break; }
        } else if (lin[0] == 'f' && lin[1] == ' ') {
            int iv[MAX_ESQUINAS], in[MAX_ESQUINAS], k = 0;
            char *p = lin + 2;
            while (*p && k < MAX_ESQUINAS) {
                p = saltar_espacios(p);
                if (!*p) break;
                int a = 0, c = 0;
                a = (int)strtol(p, &p, 10);
                if (*p == '/') {                       // v/vt/vn, v//vn o v/vt
                    p++;
                    if (*p != '/') strtol(p, &p, 10);  // vt (ignorado)
                    if (*p == '/') { p++; c = (int)strtol(p, &p, 10); }
                }
                while (*p && *p != ' ' && *p != '\t') p++;
                iv[k] = indice(a, v.n); in[k] = c ? indice(c, vn.n) : -1;
                if (iv[k] >= 0) k++;
            }
            for (int t = 1; t + 1 < k; t++) {           // abanico: (0, t, t+1)
                int e[3] = {0, t, t + 1};
                const float *P[3];
                for (int j = 0; j < 3; j++) P[j] = v.d + iv[e[j]] * 3;
                float u[3] = {P[1][0] - P[0][0], P[1][1] - P[0][1], P[1][2] - P[0][2]};
                float w[3] = {P[2][0] - P[0][0], P[2][1] - P[0][1], P[2][2] - P[0][2]};
                float nf[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
                for (int j = 0; j < 3; j++) {
                    const float *nrm = in[e[j]] >= 0 ? vn.d + in[e[j]] * 3 : nf;
                    float col[3]; sombrear(nrm, kd_actual, col);
                    lista_poner(&tri_p, P[j][0], P[j][1], P[j][2]);
                    lista_poner(&tri_c, col[0], col[1], col[2]);
                }
            }
        }
    }
    free(texto);
    free(v.d); free(vn.d);

    if (tri_p.n < 3) { free(tri_p.d); free(tri_c.d); return 0; }

    // Tamaño y centro: base en y=0, centrado en x/z
    float mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};
    for (int i = 0; i < tri_p.n; i++)
        for (int j = 0; j < 3; j++) {
            float c = tri_p.d[i * 3 + j];
            if (c < mn[j]) mn[j] = c;
            if (c > mx[j]) mx[j] = c;
        }
    float cx = (mn[0] + mx[0]) * 0.5f, cz = (mn[2] + mx[2]) * 0.5f;
    for (int i = 0; i + 2 < tri_p.n; i += 3) {
        float p[3][3];
        for (int k = 0; k < 3; k++) {
            const float *q = tri_p.d + (i + k) * 3;
            p[k][0] = (q[0] - cx) * escala; p[k][1] = (q[1] - mn[1]) * escala; p[k][2] = (q[2] - cz) * escala;
        }
        malla_tri(&mo->malla, p[0], p[1], p[2], tri_c.d + i * 3, tri_c.d + (i + 1) * 3, tri_c.d + (i + 2) * 3);
    }
    free(tri_p.d); free(tri_c.d);

    mo->triangulos = mo->malla.n / 3;
    mo->ancho = (mx[0] - mn[0]) * escala;
    mo->alto = (mx[1] - mn[1]) * escala;
    mo->fondo = (mx[2] - mn[2]) * escala;
    malla_subir(&mo->malla);
    return 1;
}

void modelo_dibujar(const Modelo *mo, float x, float y, float z, float giro_grados) {
    if (!mo->triangulos) return;
    glPushMatrix();
    glTranslatef(x, y, z);
    if (giro_grados != 0.0f) glRotatef(giro_grados, 0.0f, 1.0f, 0.0f);
    malla_dibujar(&mo->malla);
    glPopMatrix();
}

void modelo_liberar(Modelo *mo) {
    malla_liberar(&mo->malla);
    mo->triangulos = 0;
}
