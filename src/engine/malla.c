#include "engine/malla.h"
#include "engine/cubo.h"
#include <vitaGL.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef __3DS__
extern int brick3ds_buffer_valid(unsigned int id, size_t minimum_size);
#endif

void malla_iniciar(Malla *m) { m->pos = NULL; m->col = NULL; m->n = m->cap = 0; m->gpu = 0; m->vbo[0] = m->vbo[1] = 0; }

void malla_liberar(Malla *m) {
    if (m->gpu) glDeleteBuffers(2, m->vbo);
    free(m->pos); free(m->col);
    malla_iniciar(m);
}

static int reservar(Malla *m, int extra) {
    if (m->n + extra <= m->cap) return 1;
    int nueva = m->cap ? m->cap * 2 : 256;
    while (nueva < m->n + extra) nueva *= 2;
    float *p = (float *)realloc(m->pos, (size_t)nueva * 3 * sizeof(float));
    if (!p) return 0;
    m->pos = p;
    unsigned char *c = (unsigned char *)realloc(m->col, (size_t)nueva * 4);
    if (!c) return 0;
    m->col = c;
    m->cap = nueva;
    return 1;
}

static unsigned char a_byte(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    return (unsigned char)(v * 255.0f + 0.5f);
}

static void punto(Malla *m, const float *p, unsigned char r, unsigned char g, unsigned char b) {
    float *d = m->pos + m->n * 3;
    d[0] = p[0]; d[1] = p[1]; d[2] = p[2];
    unsigned char *c = m->col + m->n * 4;
    c[0] = r; c[1] = g; c[2] = b; c[3] = 255;
    m->n++;
}

void malla_quad(Malla *m, const float *a, const float *b, const float *c, const float *d,
                float r, float g, float bl) {
    if (!reservar(m, 6)) return;
    unsigned char R = a_byte(r), G = a_byte(g), B = a_byte(bl);
    punto(m, a, R, G, B); punto(m, b, R, G, B); punto(m, c, R, G, B);
    punto(m, a, R, G, B); punto(m, c, R, G, B); punto(m, d, R, G, B);
}

void malla_tri(Malla *m, const float *a, const float *b, const float *c,
               const float *ca, const float *cb, const float *cc) {
    if (!reservar(m, 3)) return;
    punto(m, a, a_byte(ca[0]), a_byte(ca[1]), a_byte(ca[2]));
    punto(m, b, a_byte(cb[0]), a_byte(cb[1]), a_byte(cb[2]));
    punto(m, c, a_byte(cc[0]), a_byte(cc[1]), a_byte(cc[2]));
}

void malla_tapa(Malla *m, float x, float y, float z, float sx, float sz,
                float r, float g, float bl) {
    float x0 = x - sx * 0.5f, x1 = x + sx * 0.5f, z0 = z - sz * 0.5f, z1 = z + sz * 0.5f;
    float a[3] = {x0, y, z0}, b[3] = {x1, y, z0}, c[3] = {x1, y, z1}, d[3] = {x0, y, z1};
    malla_quad(m, a, b, c, d, r, g, bl);
}

void malla_caja(Malla *m, float x, float y, float z, float sx, float sy, float sz,
                float r, float g, float bl) {
    float x0 = x - sx * 0.5f, x1 = x + sx * 0.5f;
    float y0 = y - sy * 0.5f, y1 = y + sy * 0.5f;
    float z0 = z - sz * 0.5f, z1 = z + sz * 0.5f;
    float A[3], B[3], C[3], D[3];
    // arriba
    A[0]=x0;A[1]=y1;A[2]=z0; B[0]=x1;B[1]=y1;B[2]=z0; C[0]=x1;C[1]=y1;C[2]=z1; D[0]=x0;D[1]=y1;D[2]=z1;
    malla_quad(m, A, B, C, D, r * BRILLO_ARRIBA, g * BRILLO_ARRIBA, bl * BRILLO_ARRIBA);
    // frente (+z)
    A[0]=x0;A[1]=y0;A[2]=z1; B[0]=x1;B[1]=y0;B[2]=z1; C[0]=x1;C[1]=y1;C[2]=z1; D[0]=x0;D[1]=y1;D[2]=z1;
    malla_quad(m, A, B, C, D, r * BRILLO_FRENTE, g * BRILLO_FRENTE, bl * BRILLO_FRENTE);
    // atrás (-z)
    A[0]=x0;A[1]=y0;A[2]=z0; B[0]=x1;B[1]=y0;B[2]=z0; C[0]=x1;C[1]=y1;C[2]=z0; D[0]=x0;D[1]=y1;D[2]=z0;
    malla_quad(m, A, B, C, D, r * BRILLO_ATRAS, g * BRILLO_ATRAS, bl * BRILLO_ATRAS);
    // derecha (+x)
    A[0]=x1;A[1]=y0;A[2]=z0; B[0]=x1;B[1]=y0;B[2]=z1; C[0]=x1;C[1]=y1;C[2]=z1; D[0]=x1;D[1]=y1;D[2]=z0;
    malla_quad(m, A, B, C, D, r * BRILLO_DER, g * BRILLO_DER, bl * BRILLO_DER);
    // izquierda (-x)
    A[0]=x0;A[1]=y0;A[2]=z0; B[0]=x0;B[1]=y0;B[2]=z1; C[0]=x0;C[1]=y1;C[2]=z1; D[0]=x0;D[1]=y1;D[2]=z0;
    malla_quad(m, A, B, C, D, r * BRILLO_IZQ, g * BRILLO_IZQ, bl * BRILLO_IZQ);
}

void malla_subir(Malla *m) {
    if (m->gpu || m->n <= 0) return;
    size_t bytes_pos = (size_t)m->n * 3u * sizeof(float);
    size_t bytes_col = (size_t)m->n * 4u;
    glGenBuffers(2, m->vbo);

    if (!m->vbo[0] || !m->vbo[1]) {
        glDeleteBuffers(2, m->vbo);
        m->vbo[0] = m->vbo[1] = 0;
        return; /* Conserva la copia CPU: se puede dibujar sin VBO. */
    }

    glBindBuffer(GL_ARRAY_BUFFER, m->vbo[0]);
    glBufferData(GL_ARRAY_BUFFER, (long)bytes_pos, m->pos, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, m->vbo[1]);
    glBufferData(GL_ARRAY_BUFFER, (long)bytes_col, m->col, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

#ifdef __3DS__
    if (!brick3ds_buffer_valid(m->vbo[0], bytes_pos) ||
        !brick3ds_buffer_valid(m->vbo[1], bytes_col)) {
        glDeleteBuffers(2, m->vbo);
        m->vbo[0] = m->vbo[1] = 0;
        return; /* No marcar GPU ni borrar datos si falló una reserva. */
    }
#endif

    free(m->pos); free(m->col);
    m->pos = NULL; m->col = NULL; m->cap = 0;
    m->gpu = 1;
}

void malla_agregar(Malla *d, const Malla *o, float dx, float dy, float dz, float escala, float giro_grados) {
    if (o->gpu || o->n <= 0 || !reservar(d, o->n)) return;
    float a = giro_grados * 3.14159265f / 180.0f, c = cosf(a), s = sinf(a);
    for (int i = 0; i < o->n; i++) {
        const float *p = o->pos + i * 3;
        float x = p[0] * escala, y = p[1] * escala, z = p[2] * escala;
        float *q = d->pos + d->n * 3;
        q[0] = x * c + z * s + dx;
        q[1] = y + dy;
        q[2] = -x * s + z * c + dz;
        memcpy(d->col + d->n * 4, o->col + i * 4, 4);
        d->n++;
    }
}

void malla_dibujar(const Malla *m) {
    if (m->n <= 0) return;
    glEnableClientState(GL_COLOR_ARRAY);
    if (m->gpu) {
        glBindBuffer(GL_ARRAY_BUFFER, m->vbo[0]);
        glVertexPointer(3, GL_FLOAT, 0, (const void *)0);
        glBindBuffer(GL_ARRAY_BUFFER, m->vbo[1]);
        glColorPointer(4, GL_UNSIGNED_BYTE, 0, (const void *)0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    } else {
        glVertexPointer(3, GL_FLOAT, 0, m->pos);
        glColorPointer(4, GL_UNSIGNED_BYTE, 0, m->col);
    }
    glDrawArrays(GL_TRIANGLES, 0, m->n);
    glDisableClientState(GL_COLOR_ARRAY);
    cubo_activar(); // vuelve a dejar listo el cubo para caja() y baldosa()
}
