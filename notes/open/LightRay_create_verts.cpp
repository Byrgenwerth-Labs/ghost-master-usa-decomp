// OPEN: LightRay.cpp, behind the second LightRay::init. 8 of 495 instructions differ, in front of the loop; the records are the same.
// Five addresses of locals are worked out before the loop. The original works out that of in1 last, ours second. The compiler moves such an address
// out of the loop in its first pass when 52 times its life isn't less than the number of instructions in the loop: ours has 10 and 509. In the
// original it was the second pass. So its loop has 12 or more instructions more in the first pass, none of which is left at the end, or the address
// of the Vec3 made of m_up_vector, which lies in in1's place, lives one step shorter.
// Tried: the cross product with casts and constructors, r /= r.length(), a reference to m_up_vector at three places (65 to 100 differ), vi counted
// apart (13 differ) and as vi + n (47), a pointer or a reference to the whole entry of m_anim_data_p (24), the angles written out (36), a colour
// copied from another corner (54), other orders in Vec3's constructor (77 to 126).

/*
================
LightRay::create_verts

Builds the rays: four corners each, a narrow end in the inner colour and a wide one in the outer colour. A ray lies flat towards the camera
================
*/
void LightRay::create_verts()
{
    ubyte in_r;
    ubyte in_g;
    ubyte in_b;
    ubyte out_r;
    ubyte out_g;
    ubyte out_b;

    m_up_vector = -camera_mgr.get_current_camera().get_dir();

    in_r = (ubyte) m_in_colour.r;
    in_g = (ubyte) m_in_colour.g;
    in_b = (ubyte) m_in_colour.b;
    out_r = (ubyte) m_out_colour.r;
    out_g = (ubyte) m_out_colour.g;
    out_b = (ubyte) m_out_colour.b;

    m_gfx_mesh_p->m_mesh.m_flags |= m_gfx_mesh_p->m_blend_mode;
    set_pivot((Vec4 &) get_pos());

    Vec4 pos = get_pos();
    gfx_vert_s *vert1_p;
    gfx_vert_s *vert2_p;
    gfx_vert_s *vert3_p;
    gfx_vert_s *vert4_p;
    packed_uv_s *uv1_p;
    packed_uv_s *uv2_p;
    packed_uv_s *uv3_p;
    packed_uv_s *uv4_p;
    packed_colour4_s *col1_p;
    packed_colour4_s *col2_p;
    packed_colour4_s *col3_p;
    packed_colour4_s *col4_p;
    int vi = 0;

    for (int i = 0; i < m_num_rays; i++) {
        Vec3 &angles = m_anim_data_p[i].angles;           // our name
        Matrix matrix;

        matrix.do_glRotatef(angles.x, Vec3(1.0f, 0.0f, 0.0f));
        matrix.do_glRotatef(angles.y, Vec3(0.0f, 1.0f, 0.0f));
        matrix.do_glRotatef(angles.z, Vec3(0.0f, 0.0f, 1.0f));

        Vec4 pos1(0.0f, m_anim_data_p[i].inner_radius, 0.0f, 1.0f);
        Vec4 pos2(0.0f, m_anim_data_p[i].outer_radius, 0.0f, 1.0f);

        pos1 = pos1 * matrix;
        pos2 = pos2 * matrix;
        pos1 += pos;
        pos2 += pos;

        Matrix billboard_mat;                           // nothing uses it
        Vec3 vec = pos2 - pos1;
        Vec3 r = vec.cross(m_up_vector);

        r.normalize();

        Vec4 in1 = pos1 + r * m_in_width;
        Vec4 in2 = pos1 - r * m_in_width;
        Vec4 out1 = pos2 + r * m_out_width;
        Vec4 out2 = pos2 - r * m_out_width;

        vert1_p = m_gfx_mesh_p->get_vert(vi++, &uv1_p, &col1_p);
        vert2_p = m_gfx_mesh_p->get_vert(vi++, &uv2_p, &col2_p);
        vert3_p = m_gfx_mesh_p->get_vert(vi++, &uv3_p, &col3_p);
        vert4_p = m_gfx_mesh_p->get_vert(vi++, &uv4_p, &col4_p);

        vert1_p->x = in1.x;
        vert1_p->y = in1.y;
        vert1_p->z = in1.z;

        vert2_p->x = out1.x;
        vert2_p->y = out1.y;
        vert2_p->z = out1.z;

        vert3_p->x = in2.x;
        vert3_p->y = in2.y;
        vert3_p->z = in2.z;

        vert4_p->x = out2.x;
        vert4_p->y = out2.y;
        vert4_p->z = out2.z;

        col1_p->r = in_r;
        col1_p->g = in_g;
        col1_p->b = in_b;

        col2_p->r = out_r;
        col2_p->g = out_g;
        col2_p->b = out_b;

        col3_p->r = in_r;
        col3_p->g = in_g;
        col3_p->b = in_b;

        col4_p->r = out_r;
        col4_p->g = out_g;
        col4_p->b = out_b;
    }
}
