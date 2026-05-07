#pragma once

#include <jni.h>
#include <vector>

struct PlayerData {
    double pos_x, pos_y, pos_z;
    double last_pos_x, last_pos_y, last_pos_z;
    float width, height;
    float eye_height;
    bool invisible;
    float team_r, team_g, team_b;
    bool has_team;
    bool same_team;
};

struct CameraData {
    double x, y, z;
};

namespace minecraft {

bool init(JNIEnv* env);
bool is_in_game(JNIEnv* env);
CameraData get_camera(JNIEnv* env, float partial_ticks);
std::vector<PlayerData> get_players(JNIEnv* env, float partial_ticks);
float get_partial_ticks(JNIEnv* env);

} // namespace minecraft
