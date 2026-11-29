// Historia principal: primer tramo jugable.
#ifndef WORLD_HISTORIA_H
#define WORLD_HISTORIA_H
void historia_iniciar(void);
int historia_activa(void);
int historia_npc_objetivo(int npc);
int historia_npc_hablar(int npc, float px, float pz);
int historia_dialogo_cerrado(int npc);
void historia_actualizar(float x, float z, int en_carro);
void historia_dibujar_hud(void);
void historia_dibujar_apagon(void);
#endif
