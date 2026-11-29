#include "world/historia.h"
#include "world/npcs.h"
#include "ui/dialogo.h"
#include "ui/ui.h"
#include <math.h>
#include <stdio.h>

enum { H_CARTEL, H_PRUEBA, H_CARRERA, H_APAGON, H_BANDERA, H_FIN };
static int paso = H_CARTEL, dialogo_pendiente = -1, apag_frames = 0, carrera_frames = 0;

void historia_iniciar(void) { paso = H_CARTEL; dialogo_pendiente = -1; apag_frames = 0; carrera_frames = 0; }
int historia_activa(void) { return paso < H_FIN; }

int historia_npc_objetivo(int npc) {
    if (paso == H_CARTEL || paso == H_BANDERA) return npc == 0;
    if (paso == H_PRUEBA) return npc == 1;
    if (paso == H_CARRERA || paso == H_APAGON) return npc == 2;
    return 0;
}

int historia_npc_hablar(int npc, float px, float pz) {
    (void)px; (void)pz;
    if (!historia_npc_objetivo(npc)) return 0;
    static const char *const cartel[] = {
        "¿Viste el cartel del Gran Premio Nacional?",
        "El clasificatorio de la ciudad es en tres días. Solo hay una plaza.",
        "Si quieres competir, tendrás que ganártela. Habla con Nico para hacer una prueba."
    };
    static const char *const prueba[] = {
        "¿Tú también vas por la plaza?",
        "Haz una vuelta de prueba: llega en carro hasta Vera, junto al cruce.",
        "El tiempo empieza ahora. ¡Nos vemos allá!"
    };
    static const char *const apagon[] = {
        "¡Se fue la luz! Hay apagones en varios sectores.",
        "Los cruces no funcionan. Nadie debe correr por aquí hasta revisar la ruta."
    };
    static const char *const bandera[] = {
        "Vera me explicó lo que pasó. No puedo autorizar la clasificatoria así.",
        "La carrera queda suspendida hasta que revisemos el recorrido.",
        "Lo siento. Primero tenemos que dejar la ciudad segura."
    };
    switch (paso) {
        case H_CARTEL: dialogo_abrir("Mara Solís", cartel, 3); break;
        case H_PRUEBA: dialogo_abrir("Nico Reyes", prueba, 3); break;
        case H_APAGON: dialogo_abrir("Vera Cruz", apagon, 2); break;
        case H_BANDERA: dialogo_abrir("Mara Solís", bandera, 3); break;
        default: return 0;
    }
    dialogo_pendiente = paso;
    return 1;
}

int historia_dialogo_cerrado(int npc) {
    if (dialogo_pendiente < 0 || !historia_npc_objetivo(npc)) return 0;
    switch (dialogo_pendiente) {
        case H_CARTEL: paso = H_PRUEBA; break;
        case H_PRUEBA: paso = H_CARRERA; carrera_frames = 0; break;
        case H_APAGON: paso = H_BANDERA; break;
        case H_BANDERA: paso = H_FIN; break;
        default: break;
    }
    dialogo_pendiente = -1;
    return 1;
}

void historia_actualizar(float x, float z, int en_carro) {
    if (apag_frames > 0) apag_frames--;
    if (paso == H_CARRERA) {
        carrera_frames++;
        float vx, vz;
        if (en_carro && npc_historia_pos(2, &vx, &vz) && hypotf(vx - x, vz - z) < 5.5f) {
            paso = H_APAGON;
            apag_frames = 100;
        }
    }
}

// Título y objetivo del paso actual (0 si la historia terminó)
int historia_textos(const char **titulo_out, char *objetivo_out, int n) {
    if (!historia_activa()) return 0;
    const char *titulo = "", *objetivo = "";
    char tiempo[56];
    switch (paso) {
        case H_CARTEL: titulo = "El cartel"; objetivo = "Habla con Mara Solís"; break;
        case H_PRUEBA: titulo = "Vuelta de prueba"; objetivo = "Habla con Nico Reyes"; break;
        case H_CARRERA:
            titulo = "Vuelta de prueba";
            snprintf(tiempo, sizeof(tiempo), "Llega en carro hasta Vera · %d:%02d", carrera_frames / 3600, (carrera_frames / 60) % 60);
            objetivo = tiempo; break;
        case H_APAGON: titulo = "Apagón"; objetivo = "Habla con Vera Cruz"; break;
        case H_BANDERA: titulo = "Bandera roja"; objetivo = "Habla con Mara Solís"; break;
        default: return 0;
    }
    *titulo_out = titulo;
    snprintf(objetivo_out, (size_t)n, "%s", objetivo);
    return 1;
}

void historia_dibujar_hud(void) {
    const char *titulo; char objetivo[64];
    if (!historia_textos(&titulo, objetivo, sizeof(objetivo))) return;
    ui_rect(14, 84, 440, 56, 0x000000B4);
    ui_texto(26, 91, 1, titulo, 0xFFE860FF);
    ui_texto(26, 115, 1, objetivo, 0xFFFFFFFF);
}

void historia_dibujar_apagon(void) {
    if (apag_frames <= 0) return;
    int transcurridos = 100 - apag_frames;
    int alpha = transcurridos < 12 ? transcurridos * 13 : (apag_frames > 12 ? 156 : apag_frames * 13);
    if (alpha < 0) alpha = 0;
    if (alpha > 156) alpha = 156;
    ui_rect(0, -16, 960, 576, (unsigned)alpha);   // el lienzo va de y=-16 a 560
}
