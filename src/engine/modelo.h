// Modelos 3D desde archivos .obj (los que exporta Blender), con sus colores .mtl.
//
// Lo que entiende:
//   v (posiciones), vn (normales), f (caras de 3 o más esquinas, se parten en triángulos),
//   mtllib / usemtl / newmtl / Kd (color de cada material).
// Lo que ignora (por ahora): texturas (vt, map_Kd), grupos, suavizado.
//
// No hay luces en el motor, así que el brillo se "pinta" en cada esquina según
// hacia dónde mira (igual que las caras de los cubitos).
#ifndef ENGINE_MODELO_H
#define ENGINE_MODELO_H

#include "engine/malla.h"

typedef struct {
    Malla malla;
    int triangulos;
    float alto, ancho, fondo;      // tamaño final (después de escalar)
} Modelo;

// Carga un .obj. El modelo queda con la base en y=0 y centrado en x/z.
// escala: multiplica el tamaño (1 = como viene del archivo). Devuelve 1 si cargó.
int  modelo_cargar_obj(Modelo *mo, const char *ruta, float escala);
void modelo_dibujar(const Modelo *mo, float x, float y, float z, float giro_grados);
void modelo_liberar(Modelo *mo);

#endif
