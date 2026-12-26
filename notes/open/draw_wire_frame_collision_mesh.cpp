// OPEN: SceneGraph.cpp, behind test_sphere_guardband_frustum_intersection. 205 of 215 instructions are the same. t is in s0 and the address of n2 in s1; in the original it's the other way round.
// The records of the original have the blocks of one more call of col.get_num_tris() behind the loop. With `col.get_num_tris();` there, which does nothing,
// all 139 records are the same, but not the registers: so something that vanished stood behind the loop and used t or n2, too. It would be a guess.
// Tried there: the call compared with t (==, <, !=) in an empty `if` or with a return, its value stored in t or in a new local, a second loop.
// Tried without effect: while instead of for; the declarations together at the top; p1, p2, p3 at their declarations; a pointer or a const reference to the
// triangle; a reference to n2; (n2 = p + normal * 10.0f).w = 1.0f (worse).

/*
================
draw_wire_frame_collision_mesh

Draws the edges of the triangles, and at each corner a line of 10 units along the normal
================
*/
void draw_wire_frame_collision_mesh(CollisionMesh &col, u_int colour)
{
    for (long t = 0; t < col.get_num_tris(); t++) {
        CollisionTri &tri = *col.get_collision_tri_p(t);                        // our name
        Vec4 p1;
        Vec4 p2;
        Vec4 p3;

        p1 = tri.m_tri_verts[0];
        p2 = tri.m_tri_verts[1];
        p3 = tri.m_tri_verts[2];

        draw_world_space_triangle(p1, p2, p3, colour);

        // A line along the normal at each corner
        {
            Vec4 normal;
            Vec4 n2;

            normal.make_plane(p1, p2, p3);

            n2 = p1 + normal * 10.0f;
            n2.w = 1.0f;
            draw_world_space_line(p1, n2, 0x80000080, 0x80000080);

            n2 = p2 + normal * 10.0f;
            n2.w = 1.0f;
            draw_world_space_line(p2, n2, 0x80000080, 0x80000080);

            n2 = p3 + normal * 10.0f;
            n2.w = 1.0f;
            draw_world_space_line(p3, n2, 0x80000080, 0x80000080);
        }
    }
}
