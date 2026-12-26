// OPEN: BaseBody.cpp, behind BaseBody::calculate_body_joint_positions. 6 of 556 instructions differ, only the places on the stack of three counters.
// The seven copies of 16 bytes go through $6, also where the compiler has lower registers free: that is COPY_QWORD of library.h, as in Font::add_line. With
// *(u_long128 *) to_p = *(u_long128 *) from_p the compiler takes $2, and 152 instructions differ.
// The counters: tried without effect are for, while, do and while (true) for the innermost loop, ++ inside and outside of the index, all three
// outer loops as for and do, each local declared further out, a loop round the copy that runs once. One more use of num_same_verts in the innermost
// loops of the first two tables puts all three counters where the original has them (a second num_same_verts--; as a test, which is wrong of
// course): so a use of it is missing there that left no code. What it was isn't known.

/*
================
BaseBody::skin_body

Moves the vertices with the limbs. The file has four tables, for vertices that follow four, three, two limbs or one. In each: how
many groups; for a group the number of its sets and four limb numbers; for a set the number of its vertices and four weights; for a
vertex in how many places it stands, and those places
================
*/
void BaseBody::skin_body()
{
    Vec3 *gif1_p;
    Vec3 *gif2_p;
    float frac;
    Vec3 post;
    long num_same_verts;
    long total;
    int *weight_table_p;

    weight_table_p = get_weight4();
    total = *weight_table_p++;
    while (total) {
        int limbs = *weight_table_p++;
        int *limbs_p = weight_table_p;

        weight_table_p += 4;
        while (limbs) {
            int weights = *weight_table_p++;
            float *fweights_p = (float *) weight_table_p;

            weight_table_p += 4;
            while (weights) {
                num_same_verts = *weight_table_p++;
                gif1_p = (Vec3 *) &m_gif_packets_p[*weight_table_p];
                gif2_p = (Vec3 *) &m_draw_gif_packets_p[*weight_table_p++];
                COPY_QWORD(gif2_p, gif1_p);

                frac = fweights_p[0];
                post = *gif1_p * m_skin_matrix_p[limbs_p[0]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                frac = fweights_p[1];
                post = *gif1_p * m_skin_matrix_p[limbs_p[1]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                frac = fweights_p[2];
                post = *gif1_p * m_skin_matrix_p[limbs_p[2]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                frac = fweights_p[3];
                post = *gif1_p * m_skin_matrix_p[limbs_p[3]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                num_same_verts--;
                while (num_same_verts) {
                    COPY_QWORD(&m_draw_gif_packets_p[*weight_table_p++], gif2_p);
                    num_same_verts--;
                }
                weights--;
            }
            limbs--;
        }
        total--;
    }

    weight_table_p = get_weight3();
    total = *weight_table_p++;
    while (total) {
        int limbs = *weight_table_p++;
        int *limbs_p = weight_table_p;

        weight_table_p += 4;
        while (limbs) {
            int weights = *weight_table_p++;
            float *fweights_p = (float *) weight_table_p;

            weight_table_p += 4;
            while (weights) {
                num_same_verts = *weight_table_p++;
                gif1_p = (Vec3 *) &m_gif_packets_p[*weight_table_p];
                gif2_p = (Vec3 *) &m_draw_gif_packets_p[*weight_table_p++];
                COPY_QWORD(gif2_p, gif1_p);

                frac = fweights_p[0];
                post = *gif1_p * m_skin_matrix_p[limbs_p[0]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                frac = fweights_p[1];
                post = *gif1_p * m_skin_matrix_p[limbs_p[1]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                frac = fweights_p[2];
                post = *gif1_p * m_skin_matrix_p[limbs_p[2]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                num_same_verts--;
                while (num_same_verts) {
                    COPY_QWORD(&m_draw_gif_packets_p[*weight_table_p++], gif2_p);
                    num_same_verts--;
                }
                weights--;
            }
            limbs--;
        }
        total--;
    }

    weight_table_p = get_weight2();
    total = *weight_table_p++;
    while (total) {
        long limbs = *weight_table_p++;
        int *limbs_p = weight_table_p;

        weight_table_p += 4;
        while (limbs) {
            int weights = *weight_table_p++;
            float *fweights_p = (float *) weight_table_p;

            weight_table_p += 4;
            while (weights) {
                num_same_verts = *weight_table_p++;
                gif1_p = (Vec3 *) &m_gif_packets_p[*weight_table_p];
                gif2_p = (Vec3 *) &m_draw_gif_packets_p[*weight_table_p++];
                COPY_QWORD(gif2_p, gif1_p);

                frac = fweights_p[0];
                post = *gif1_p * m_skin_matrix_p[limbs_p[0]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                frac = fweights_p[1];
                post = *gif1_p * m_skin_matrix_p[limbs_p[1]];
                gif2_p->x += (post.x - gif1_p->x) * frac;
                gif2_p->y += (post.y - gif1_p->y) * frac;
                gif2_p->z += (post.z - gif1_p->z) * frac;

                num_same_verts--;
                while (num_same_verts) {
                    COPY_QWORD(&m_draw_gif_packets_p[*weight_table_p++], gif2_p);
                    num_same_verts--;
                }
                weights--;
            }
            limbs--;
        }
        total--;
    }

    weight_table_p = get_weight1();
    total = *weight_table_p++;
    while (total) {
        int limbs = *weight_table_p++;
        int *limbs_p = weight_table_p;

        weight_table_p += 4;
        while (limbs) {
            int weights = *weight_table_p++;

            weight_table_p += 4;
            while (weights) {
                num_same_verts = *weight_table_p++;
                gif1_p = (Vec3 *) &m_gif_packets_p[*weight_table_p];
                gif2_p = (Vec3 *) &m_draw_gif_packets_p[*weight_table_p++];
                *gif2_p = *gif1_p * m_skin_matrix_p[limbs_p[0]];

                num_same_verts--;
                while (num_same_verts) {
                    COPY_QWORD(&m_draw_gif_packets_p[*weight_table_p++], gif2_p);
                    num_same_verts--;
                }
                weights--;
            }
            limbs--;
        }
        total--;
    }
}
