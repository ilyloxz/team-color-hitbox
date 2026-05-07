#include "renderer.h"
#include <windows.h>
#include <GL/gl.h>

namespace renderer {

Config config;

static void draw_outlined_box(double minX, double minY, double minZ,
                               double maxX, double maxY, double maxZ,
                               float r, float g, float b, float a) {
    glColor4f(r, g, b, a);

    // Bottom face
    glBegin(GL_LINE_STRIP);
    glVertex3d(minX, minY, minZ);
    glVertex3d(maxX, minY, minZ);
    glVertex3d(maxX, minY, maxZ);
    glVertex3d(minX, minY, maxZ);
    glVertex3d(minX, minY, minZ);
    glEnd();

    // Top face
    glBegin(GL_LINE_STRIP);
    glVertex3d(minX, maxY, minZ);
    glVertex3d(maxX, maxY, minZ);
    glVertex3d(maxX, maxY, maxZ);
    glVertex3d(minX, maxY, maxZ);
    glVertex3d(minX, maxY, minZ);
    glEnd();

    // Vertical edges
    glBegin(GL_LINES);
    glVertex3d(minX, minY, minZ);
    glVertex3d(minX, maxY, minZ);
    glVertex3d(maxX, minY, minZ);
    glVertex3d(maxX, maxY, minZ);
    glVertex3d(maxX, minY, maxZ);
    glVertex3d(maxX, maxY, maxZ);
    glVertex3d(minX, minY, maxZ);
    glVertex3d(minX, maxY, maxZ);
    glEnd();
}

static void draw_filled_box(double minX, double minY, double minZ,
                             double maxX, double maxY, double maxZ,
                             float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);

    // Bottom
    glVertex3d(minX, minY, minZ);
    glVertex3d(maxX, minY, minZ);
    glVertex3d(maxX, minY, maxZ);
    glVertex3d(minX, minY, maxZ);

    // Top
    glVertex3d(minX, maxY, minZ);
    glVertex3d(minX, maxY, maxZ);
    glVertex3d(maxX, maxY, maxZ);
    glVertex3d(maxX, maxY, minZ);

    // North
    glVertex3d(minX, minY, minZ);
    glVertex3d(minX, maxY, minZ);
    glVertex3d(maxX, maxY, minZ);
    glVertex3d(maxX, minY, minZ);

    // South
    glVertex3d(minX, minY, maxZ);
    glVertex3d(maxX, minY, maxZ);
    glVertex3d(maxX, maxY, maxZ);
    glVertex3d(minX, maxY, maxZ);

    // West
    glVertex3d(minX, minY, minZ);
    glVertex3d(minX, minY, maxZ);
    glVertex3d(minX, maxY, maxZ);
    glVertex3d(minX, maxY, minZ);

    // East
    glVertex3d(maxX, minY, minZ);
    glVertex3d(maxX, maxY, minZ);
    glVertex3d(maxX, maxY, maxZ);
    glVertex3d(maxX, minY, maxZ);

    glEnd();
}

static void draw_eye_line(double minX, double eyeY, double minZ,
                           double maxX, double maxZ,
                           float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_LINE_STRIP);
    glVertex3d(minX, eyeY, minZ);
    glVertex3d(maxX, eyeY, minZ);
    glVertex3d(maxX, eyeY, maxZ);
    glVertex3d(minX, eyeY, maxZ);
    glVertex3d(minX, eyeY, minZ);
    glEnd();
}

void render_hitboxes(const std::vector<PlayerData>& players, const CameraData& camera, float partial_ticks) {
    if (!config.enabled || players.empty()) return;

    // Save OpenGL state
    glPushMatrix();
    glPushAttrib(GL_ALL_ATTRIB_BITS);

    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);
    glLineWidth(config.line_width);

    if (config.through_walls) {
        glDisable(GL_DEPTH_TEST);
    }

    for (const auto& player : players) {
        if (!player.has_team) continue;
        if (player.invisible && !config.show_invisible) continue;
        if (player.same_team && !config.show_own_team) continue;

        // Interpolate position
        double x = player.last_pos_x + (player.pos_x - player.last_pos_x) * partial_ticks;
        double y = player.last_pos_y + (player.pos_y - player.last_pos_y) * partial_ticks;
        double z = player.last_pos_z + (player.pos_z - player.last_pos_z) * partial_ticks;

        double half_w = player.width / 2.0;

        double minX = x - half_w - camera.x;
        double minY = y - camera.y;
        double minZ = z - half_w - camera.z;
        double maxX = x + half_w - camera.x;
        double maxY = y + player.height - camera.y;
        double maxZ = z + half_w - camera.z;

        // Outlined hitbox
        draw_outlined_box(minX, minY, minZ, maxX, maxY, maxZ,
                         player.team_r, player.team_g, player.team_b, config.opacity);

        // Filled hitbox
        if (config.filled) {
            glDisable(GL_CULL_FACE);
            draw_filled_box(minX, minY, minZ, maxX, maxY, maxZ,
                          player.team_r, player.team_g, player.team_b, config.fill_opacity);
            glEnable(GL_CULL_FACE);
        }

        // Eye line
        if (config.eye_line) {
            double eyeY = y + player.eye_height - camera.y;
            draw_eye_line(minX, eyeY, minZ, maxX, maxZ,
                        player.team_r, player.team_g, player.team_b, config.opacity);
        }
    }

    // Restore OpenGL state
    glPopAttrib();
    glPopMatrix();
}

} // namespace renderer
