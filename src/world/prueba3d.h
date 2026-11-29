// PRUEBA: un modelo .obj (trofeo del Gran Premio) girando cerca del inicio.
// Sirve para comprobar que el cargador de modelos (engine/modelo.c) funciona.
#ifndef WORLD_PRUEBA3D_H
#define WORLD_PRUEBA3D_H
void prueba3d_iniciar(float px, float pz);   // después de ciudad_inicio
void prueba3d_actualizar(void);
void prueba3d_dibujar(void);                 // junto con el resto del mundo 3D
int  prueba3d_choca(float x, float z, float radio);
#endif
