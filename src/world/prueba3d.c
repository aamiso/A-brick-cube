// PRUEBA del cargador .obj: trofeo girando cerca de donde empieza el jugador
#include "world/prueba3d.h"
#include "world/ciudad.h"
#include "engine/modelo.h"
#include <math.h>

#ifdef __3DS__
#define RUTA_MODELOS3D "romfs:/modelos3d/"
#else
#define RUTA_MODELOS3D "app0:data/modelos3d/"
#endif

static Modelo trofeo;
static float tx, tz, giro = 0.0f;
static int listo = 0;

void prueba3d_iniciar(float px, float pz) {
    if (!modelo_cargar_obj(&trofeo, RUTA_MODELOS3D "trofeo.obj", 1.5f)) return;
    // Busca un sitio libre cerca del inicio (vueltas cada vez más grandes)
    tx = px + 4.0f; tz = pz;
    for (float r = 3.5f; r < 14.0f; r += 1.5f) {
        for (int a = 0; a < 12; a++) {
            float x = px + cosf(a * 0.5236f) * r, z = pz + sinf(a * 0.5236f) * r;
            if (!ciudad_choca(x, z, 1.3f)) { tx = x; tz = z; listo = 1; return; }
        }
    }
    listo = 1;
}

void prueba3d_actualizar(void) { giro += 1.2f; if (giro >= 360.0f) giro -= 360.0f; }

void prueba3d_dibujar(void) { if (listo) modelo_dibujar(&trofeo, tx, 0.0f, tz, giro); }

int prueba3d_choca(float x, float z, float radio) {
    if (!listo) return 0;
    float r = trofeo.ancho * 0.5f + radio, dx = x - tx, dz = z - tz;
    return dx * dx + dz * dz < r * r;
}
