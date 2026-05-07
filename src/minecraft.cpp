#include "minecraft.h"
#include <cstring>

namespace minecraft {

// Cached class and method/field IDs
static bool initialized = false;

// Minecraft class
static jclass cls_minecraft = nullptr;
static jmethodID mid_get_minecraft = nullptr;
static jfieldID fid_the_player = nullptr;
static jfieldID fid_the_world = nullptr;
static jfieldID fid_render_manager = nullptr;
static jfieldID fid_timer = nullptr;

// Timer class
static jclass cls_timer = nullptr;
static jfieldID fid_render_partial_ticks = nullptr;

// World class
static jfieldID fid_player_entities = nullptr;

// Entity class
static jclass cls_entity = nullptr;
static jfieldID fid_pos_x = nullptr;
static jfieldID fid_pos_y = nullptr;
static jfieldID fid_pos_z = nullptr;
static jfieldID fid_last_pos_x = nullptr;
static jfieldID fid_last_pos_y = nullptr;
static jfieldID fid_last_pos_z = nullptr;
static jfieldID fid_width = nullptr;
static jfieldID fid_height = nullptr;
static jmethodID mid_is_invisible = nullptr;
static jmethodID mid_get_eye_height = nullptr;
static jmethodID mid_get_name = nullptr;
static jmethodID mid_get_display_name = nullptr;
static jmethodID mid_is_on_same_team = nullptr;

// EntityPlayer class
static jclass cls_entity_player = nullptr;
static jmethodID mid_get_current_armor = nullptr;

// RenderManager class
static jclass cls_render_manager = nullptr;
static jfieldID fid_viewer_pos_x = nullptr;
static jfieldID fid_viewer_pos_y = nullptr;
static jfieldID fid_viewer_pos_z = nullptr;

// Scoreboard
static jclass cls_world = nullptr;
static jmethodID mid_get_scoreboard = nullptr;
static jclass cls_scoreboard = nullptr;
static jmethodID mid_get_players_team = nullptr;
static jclass cls_team = nullptr;
static jmethodID mid_get_color_prefix = nullptr;

// ItemArmor
static jclass cls_item_armor = nullptr;
static jmethodID mid_get_color = nullptr;
static jmethodID mid_get_item = nullptr;

// IChatComponent
static jmethodID mid_get_formatted_text = nullptr;

// List
static jmethodID mid_list_size = nullptr;
static jmethodID mid_list_get = nullptr;

struct ColorMapping {
    char code;
    float r, g, b;
};

static const ColorMapping COLOR_CODES[] = {
    {'0', 0.0f, 0.0f, 0.0f},
    {'1', 0.0f, 0.0f, 0.667f},
    {'2', 0.0f, 0.667f, 0.0f},
    {'3', 0.0f, 0.667f, 0.667f},
    {'4', 0.667f, 0.0f, 0.0f},
    {'5', 0.667f, 0.0f, 0.667f},
    {'6', 1.0f, 0.667f, 0.0f},
    {'7', 0.667f, 0.667f, 0.667f},
    {'8', 0.333f, 0.333f, 0.333f},
    {'9', 0.333f, 0.333f, 1.0f},
    {'a', 0.333f, 1.0f, 0.333f},
    {'b', 0.333f, 1.0f, 1.0f},
    {'c', 1.0f, 0.333f, 0.333f},
    {'d', 1.0f, 0.333f, 1.0f},
    {'e', 1.0f, 1.0f, 0.333f},
    {'f', 1.0f, 1.0f, 1.0f},
};

static jclass try_find_class(JNIEnv* env, const char** names, int count) {
    for (int i = 0; i < count; i++) {
        jclass cls = env->FindClass(names[i]);
        if (cls) return (jclass)env->NewGlobalRef(cls);
        env->ExceptionClear();
    }
    return nullptr;
}

static jfieldID try_find_field(JNIEnv* env, jclass cls, const char** names, int count, const char* sig) {
    for (int i = 0; i < count; i++) {
        jfieldID fid = env->GetFieldID(cls, names[i], sig);
        if (fid) return fid;
        env->ExceptionClear();
    }
    return nullptr;
}

static jmethodID try_find_method(JNIEnv* env, jclass cls, const char** names, int count, const char* sig) {
    for (int i = 0; i < count; i++) {
        jmethodID mid = env->GetMethodID(cls, names[i], sig);
        if (mid) return mid;
        env->ExceptionClear();
    }
    return nullptr;
}

static jmethodID try_find_static_method(JNIEnv* env, jclass cls, const char** names, int count, const char* sig) {
    for (int i = 0; i < count; i++) {
        jmethodID mid = env->GetStaticMethodID(cls, names[i], sig);
        if (mid) return mid;
        env->ExceptionClear();
    }
    return nullptr;
}

static bool parse_color_code(char code, float& r, float& g, float& b) {
    char lower = (code >= 'A' && code <= 'F') ? (code - 'A' + 'a') : code;
    for (const auto& mapping : COLOR_CODES) {
        if (mapping.code == lower) {
            r = mapping.r;
            g = mapping.g;
            b = mapping.b;
            return true;
        }
    }
    return false;
}

static bool get_team_color_from_prefix(JNIEnv* env, jstring prefix, float& r, float& g, float& b) {
    if (!prefix) return false;
    const char* str = env->GetStringUTFChars(prefix, nullptr);
    if (!str) return false;

    bool found = false;
    int len = (int)strlen(str);
    // Search for the last section sign (§ = 0xC2 0xA7 in UTF-8)
    for (int i = len - 1; i >= 1; i--) {
        if ((unsigned char)str[i - 1] == 0xC2 && (unsigned char)str[i] == 0xA7 && i + 1 < len) {
            found = parse_color_code(str[i + 1], r, g, b);
            if (found) break;
        }
        // Also handle raw § character
        if (str[i - 1] == '\xA7') {
            found = parse_color_code(str[i], r, g, b);
            if (found) break;
        }
    }

    env->ReleaseStringUTFChars(prefix, str);
    return found;
}

bool init(JNIEnv* env) {
    if (initialized) return true;

    // Find Minecraft class (try MCP then notch names)
    const char* mc_names[] = {"net/minecraft/client/Minecraft", "ave"};
    cls_minecraft = try_find_class(env, mc_names, 2);
    if (!cls_minecraft) return false;

    // getMinecraft() static method
    const char* gmc_names[] = {"getMinecraft", "func_71410_x", "B"};
    const char* mc_sig_ret = nullptr;
    for (const char* n : {"()Lnet/minecraft/client/Minecraft;", "()Lave;"}) {
        mid_get_minecraft = try_find_static_method(env, cls_minecraft, gmc_names, 3, n);
        if (mid_get_minecraft) { mc_sig_ret = n; break; }
    }
    if (!mid_get_minecraft) return false;

    // Determine the class descriptor for Minecraft (for field signatures)
    bool uses_mcp = (mc_sig_ret[0] == '(' && mc_sig_ret[2] == 'L' && mc_sig_ret[3] == 'n');

    // thePlayer field
    if (uses_mcp) {
        const char* tp_names[] = {"thePlayer", "field_71439_g", "h"};
        const char* tp_sigs[] = {"Lnet/minecraft/client/entity/EntityPlayerSP;", "Lbew;"};
        for (const char* sig : tp_sigs) {
            fid_the_player = try_find_field(env, cls_minecraft, tp_names, 3, sig);
            if (fid_the_player) break;
        }
    } else {
        const char* tp_names[] = {"h", "thePlayer", "field_71439_g"};
        const char* tp_sigs[] = {"Lbew;", "Lnet/minecraft/client/entity/EntityPlayerSP;"};
        for (const char* sig : tp_sigs) {
            fid_the_player = try_find_field(env, cls_minecraft, tp_names, 3, sig);
            if (fid_the_player) break;
        }
    }

    // theWorld field
    const char* tw_names[] = {"theWorld", "field_71441_e", "f"};
    const char* tw_sigs[] = {"Lnet/minecraft/client/multiplayer/WorldClient;", "Lbdb;"};
    for (const char* sig : tw_sigs) {
        fid_the_world = try_find_field(env, cls_minecraft, tw_names, 3, sig);
        if (fid_the_world) break;
    }

    // renderManager field (on Minecraft)
    const char* rm_names[] = {"getRenderManager", "func_175598_ae", "aa"};
    const char* rm_sigs[] = {"()Lnet/minecraft/client/renderer/entity/RenderManager;", "()Lbiu;"};
    for (const char* sig : rm_sigs) {
        jmethodID mid = try_find_method(env, cls_minecraft, rm_names, 3, sig);
        if (mid) {
            // We'll use a method call approach instead of field
            fid_render_manager = nullptr;
            break;
        }
    }

    // Timer field
    const char* timer_names[] = {"timer", "field_71428_T", "Y"};
    const char* timer_sigs[] = {"Lnet/minecraft/util/Timer;", "Lavs;"};
    for (const char* sig : timer_sigs) {
        fid_timer = try_find_field(env, cls_minecraft, timer_names, 3, sig);
        if (fid_timer) break;
    }

    // Timer class
    const char* timer_cls_names[] = {"net/minecraft/util/Timer", "avs"};
    cls_timer = try_find_class(env, timer_cls_names, 2);
    if (cls_timer) {
        const char* rpt_names[] = {"renderPartialTicks", "field_74281_c", "c"};
        fid_render_partial_ticks = try_find_field(env, cls_timer, rpt_names, 3, "F");
    }

    // Entity class
    const char* entity_names[] = {"net/minecraft/entity/Entity", "pk"};
    cls_entity = try_find_class(env, entity_names, 2);
    if (cls_entity) {
        const char* px_names[] = {"posX", "field_70165_t", "s"};
        fid_pos_x = try_find_field(env, cls_entity, px_names, 3, "D");

        const char* py_names[] = {"posY", "field_70163_u", "t"};
        fid_pos_y = try_find_field(env, cls_entity, py_names, 3, "D");

        const char* pz_names[] = {"posZ", "field_70161_v", "u"};
        fid_pos_z = try_find_field(env, cls_entity, pz_names, 3, "D");

        const char* lpx_names[] = {"lastTickPosX", "field_70142_S", "P"};
        fid_last_pos_x = try_find_field(env, cls_entity, lpx_names, 3, "D");

        const char* lpy_names[] = {"lastTickPosY", "field_70137_T", "Q"};
        fid_last_pos_y = try_find_field(env, cls_entity, lpy_names, 3, "D");

        const char* lpz_names[] = {"lastTickPosZ", "field_70136_U", "R"};
        fid_last_pos_z = try_find_field(env, cls_entity, lpz_names, 3, "D");

        const char* w_names[] = {"width", "field_70130_N", "J"};
        fid_width = try_find_field(env, cls_entity, w_names, 3, "F");

        const char* h_names[] = {"height", "field_70131_O", "K"};
        fid_height = try_find_field(env, cls_entity, h_names, 3, "F");

        const char* invis_names[] = {"isInvisible", "func_82150_aj", "ax"};
        mid_is_invisible = try_find_method(env, cls_entity, invis_names, 3, "()Z");

        const char* eye_names[] = {"getEyeHeight", "func_70047_e", "aU"};
        mid_get_eye_height = try_find_method(env, cls_entity, eye_names, 3, "()F");

        const char* name_names[] = {"getName", "func_70005_c_", "e_"};
        mid_get_name = try_find_method(env, cls_entity, name_names, 3, "()Ljava/lang/String;");

        const char* dn_names[] = {"getDisplayName", "func_145748_c_", "f_"};
        const char* dn_sigs[] = {"()Lnet/minecraft/util/IChatComponent;", "()Led;"};
        for (const char* sig : dn_sigs) {
            mid_get_display_name = try_find_method(env, cls_entity, dn_names, 3, sig);
            if (mid_get_display_name) break;
        }

        const char* st_names[] = {"isOnSameTeam", "func_184191_r", "a"};
        const char* st_sigs[] = {"(Lnet/minecraft/entity/EntityLivingBase;)Z", "(Lpr;)Z"};
        for (const char* sig : st_sigs) {
            mid_is_on_same_team = try_find_method(env, cls_entity, st_names, 3, sig);
            if (mid_is_on_same_team) break;
        }
    }

    // EntityPlayer class
    const char* ep_names[] = {"net/minecraft/entity/player/EntityPlayer", "wn"};
    cls_entity_player = try_find_class(env, ep_names, 2);
    if (cls_entity_player) {
        const char* ca_names[] = {"getCurrentArmor", "func_82169_q", "p"};
        const char* ca_sigs[] = {"(I)Lnet/minecraft/item/ItemStack;", "(I)Ladd;"};
        for (const char* sig : ca_sigs) {
            mid_get_current_armor = try_find_method(env, cls_entity_player, ca_names, 3, sig);
            if (mid_get_current_armor) break;
        }
    }

    // RenderManager class
    const char* rmc_names[] = {"net/minecraft/client/renderer/entity/RenderManager", "biu"};
    cls_render_manager = try_find_class(env, rmc_names, 2);
    if (cls_render_manager) {
        const char* vpx_names[] = {"viewerPosX", "field_78725_b", "o"};
        fid_viewer_pos_x = try_find_field(env, cls_render_manager, vpx_names, 3, "D");

        const char* vpy_names[] = {"viewerPosY", "field_78726_c", "p"};
        fid_viewer_pos_y = try_find_field(env, cls_render_manager, vpy_names, 3, "D");

        const char* vpz_names[] = {"viewerPosZ", "field_78723_d", "q"};
        fid_viewer_pos_z = try_find_field(env, cls_render_manager, vpz_names, 3, "D");
    }

    // World class
    const char* world_names[] = {"net/minecraft/world/World", "adm"};
    cls_world = try_find_class(env, world_names, 2);
    if (cls_world) {
        const char* pe_names[] = {"playerEntities", "field_73010_i", "j"};
        fid_player_entities = try_find_field(env, cls_world, pe_names, 3, "Ljava/util/List;");

        const char* gs_names[] = {"getScoreboard", "func_96441_U", "V"};
        const char* gs_sigs[] = {"()Lnet/minecraft/scoreboard/Scoreboard;", "()Lavm;"};
        for (const char* sig : gs_sigs) {
            mid_get_scoreboard = try_find_method(env, cls_world, gs_names, 3, sig);
            if (mid_get_scoreboard) break;
        }
    }

    // Scoreboard class
    const char* sb_names[] = {"net/minecraft/scoreboard/Scoreboard", "avm"};
    cls_scoreboard = try_find_class(env, sb_names, 2);
    if (cls_scoreboard) {
        const char* gpt_names[] = {"getPlayersTeam", "func_96509_i", "e"};
        const char* gpt_sigs[] = {
            "(Ljava/lang/String;)Lnet/minecraft/scoreboard/ScorePlayerTeam;",
            "(Ljava/lang/String;)Lavn;"
        };
        for (const char* sig : gpt_sigs) {
            mid_get_players_team = try_find_method(env, cls_scoreboard, gpt_names, 3, sig);
            if (mid_get_players_team) break;
        }
    }

    // ScorePlayerTeam class
    const char* spt_names[] = {"net/minecraft/scoreboard/ScorePlayerTeam", "avn"};
    cls_team = try_find_class(env, spt_names, 2);
    if (cls_team) {
        const char* gcp_names[] = {"getColorPrefix", "func_142054_a", "b"};
        mid_get_color_prefix = try_find_method(env, cls_team, gcp_names, 3, "()Ljava/lang/String;");
    }

    // IChatComponent
    jclass cls_chat = nullptr;
    const char* chat_names[] = {"net/minecraft/util/IChatComponent", "ed"};
    cls_chat = try_find_class(env, chat_names, 2);
    if (cls_chat) {
        const char* gft_names[] = {"getFormattedText", "func_150254_d", "e"};
        mid_get_formatted_text = try_find_method(env, cls_chat, gft_names, 3, "()Ljava/lang/String;");
        env->DeleteGlobalRef(cls_chat);
    }

    // java.util.List
    jclass cls_list = env->FindClass("java/util/List");
    if (cls_list) {
        mid_list_size = env->GetMethodID(cls_list, "size", "()I");
        mid_list_get = env->GetMethodID(cls_list, "get", "(I)Ljava/lang/Object;");
        env->DeleteLocalRef(cls_list);
    }

    // ItemArmor class
    const char* ia_names[] = {"net/minecraft/item/ItemArmor", "aco"};
    cls_item_armor = try_find_class(env, ia_names, 2);
    if (cls_item_armor) {
        const char* gc_names[] = {"getColor", "func_82814_b", "b"};
        const char* gc_sigs[] = {
            "(Lnet/minecraft/item/ItemStack;)I",
            "(Ladd;)I"
        };
        for (const char* sig : gc_sigs) {
            mid_get_color = try_find_method(env, cls_item_armor, gc_names, 3, sig);
            if (mid_get_color) break;
        }
    }

    // ItemStack.getItem()
    jclass cls_item_stack = nullptr;
    const char* is_names[] = {"net/minecraft/item/ItemStack", "add"};
    cls_item_stack = try_find_class(env, is_names, 2);
    if (cls_item_stack) {
        const char* gi_names[] = {"getItem", "func_77973_b", "b"};
        const char* gi_sigs[] = {"()Lnet/minecraft/item/Item;", "()Ladb;"};
        for (const char* sig : gi_sigs) {
            mid_get_item = try_find_method(env, cls_item_stack, gi_names, 3, sig);
            if (mid_get_item) break;
        }
        env->DeleteGlobalRef(cls_item_stack);
    }

    initialized = (cls_minecraft && mid_get_minecraft);
    return initialized;
}

static jobject get_minecraft_instance(JNIEnv* env) {
    return env->CallStaticObjectMethod(cls_minecraft, mid_get_minecraft);
}

bool is_in_game(JNIEnv* env) {
    if (!initialized) return false;
    jobject mc = get_minecraft_instance(env);
    if (!mc) return false;

    bool result = false;
    if (fid_the_player && fid_the_world) {
        jobject player = env->GetObjectField(mc, fid_the_player);
        jobject world = env->GetObjectField(mc, fid_the_world);
        result = (player != nullptr && world != nullptr);
        if (player) env->DeleteLocalRef(player);
        if (world) env->DeleteLocalRef(world);
    }
    env->DeleteLocalRef(mc);
    return result;
}

float get_partial_ticks(JNIEnv* env) {
    if (!fid_timer || !fid_render_partial_ticks) return 0.0f;

    jobject mc = get_minecraft_instance(env);
    if (!mc) return 0.0f;

    jobject timer = env->GetObjectField(mc, fid_timer);
    env->DeleteLocalRef(mc);
    if (!timer) return 0.0f;

    float pt = env->GetFloatField(timer, fid_render_partial_ticks);
    env->DeleteLocalRef(timer);
    return pt;
}

CameraData get_camera(JNIEnv* env, float partial_ticks) {
    CameraData cam = {0, 0, 0};

    jobject mc = get_minecraft_instance(env);
    if (!mc) return cam;

    // Try to get RenderManager and read viewerPos
    const char* grm_names[] = {"getRenderManager", "func_175598_ae", "aa"};
    const char* grm_sigs[] = {
        "()Lnet/minecraft/client/renderer/entity/RenderManager;",
        "()Lbiu;"
    };
    jobject rm = nullptr;
    for (const char* sig : grm_sigs) {
        jmethodID mid = try_find_method(env, cls_minecraft, grm_names, 3, sig);
        if (mid) {
            rm = env->CallObjectMethod(mc, mid);
            if (rm) break;
            env->ExceptionClear();
        }
    }

    if (rm && fid_viewer_pos_x && fid_viewer_pos_y && fid_viewer_pos_z) {
        cam.x = env->GetDoubleField(rm, fid_viewer_pos_x);
        cam.y = env->GetDoubleField(rm, fid_viewer_pos_y);
        cam.z = env->GetDoubleField(rm, fid_viewer_pos_z);
    }

    if (rm) env->DeleteLocalRef(rm);
    env->DeleteLocalRef(mc);
    return cam;
}

static bool detect_team_color(JNIEnv* env, jobject player, jobject world, float& r, float& g, float& b) {
    // Method 1: Scoreboard team prefix
    if (mid_get_scoreboard && mid_get_players_team && mid_get_name && mid_get_color_prefix) {
        jobject scoreboard = env->CallObjectMethod(world, mid_get_scoreboard);
        if (scoreboard) {
            jstring name = (jstring)env->CallObjectMethod(player, mid_get_name);
            if (name) {
                jobject team = env->CallObjectMethod(scoreboard, mid_get_players_team, name);
                if (team) {
                    jstring prefix = (jstring)env->CallObjectMethod(team, mid_get_color_prefix);
                    if (prefix) {
                        bool found = get_team_color_from_prefix(env, prefix, r, g, b);
                        env->DeleteLocalRef(prefix);
                        env->DeleteLocalRef(team);
                        env->DeleteLocalRef(name);
                        env->DeleteLocalRef(scoreboard);
                        if (found) return true;
                    } else {
                        env->DeleteLocalRef(team);
                    }
                }
                env->DeleteLocalRef(name);
            }
            env->DeleteLocalRef(scoreboard);
        }
    }

    // Method 2: Leather armor color
    if (mid_get_current_armor && mid_get_item && cls_item_armor && mid_get_color) {
        for (int slot = 0; slot < 4; slot++) {
            jobject stack = env->CallObjectMethod(player, mid_get_current_armor, slot);
            if (stack) {
                jobject item = env->CallObjectMethod(stack, mid_get_item);
                if (item && env->IsInstanceOf(item, cls_item_armor)) {
                    jint color = env->CallIntMethod(item, mid_get_color, stack);
                    if (color != 10511680) { // Not default leather color
                        r = ((color >> 16) & 0xFF) / 255.0f;
                        g = ((color >> 8) & 0xFF) / 255.0f;
                        b = (color & 0xFF) / 255.0f;
                        if (item) env->DeleteLocalRef(item);
                        env->DeleteLocalRef(stack);
                        return true;
                    }
                }
                if (item) env->DeleteLocalRef(item);
                env->DeleteLocalRef(stack);
            }
        }
    }

    // Method 3: Display name color
    if (mid_get_display_name && mid_get_formatted_text) {
        jobject display_name = env->CallObjectMethod(player, mid_get_display_name);
        if (display_name) {
            jstring formatted = (jstring)env->CallObjectMethod(display_name, mid_get_formatted_text);
            if (formatted) {
                bool found = get_team_color_from_prefix(env, formatted, r, g, b);
                env->DeleteLocalRef(formatted);
                env->DeleteLocalRef(display_name);
                if (found) return true;
            } else {
                env->DeleteLocalRef(display_name);
            }
        }
    }

    return false;
}

std::vector<PlayerData> get_players(JNIEnv* env, float partial_ticks) {
    std::vector<PlayerData> players;

    jobject mc = get_minecraft_instance(env);
    if (!mc) return players;

    jobject the_player = env->GetObjectField(mc, fid_the_player);
    jobject world = env->GetObjectField(mc, fid_the_world);
    if (!the_player || !world || !fid_player_entities) {
        if (the_player) env->DeleteLocalRef(the_player);
        if (world) env->DeleteLocalRef(world);
        env->DeleteLocalRef(mc);
        return players;
    }

    jobject player_list = env->GetObjectField(world, fid_player_entities);
    if (!player_list || !mid_list_size || !mid_list_get) {
        if (player_list) env->DeleteLocalRef(player_list);
        env->DeleteLocalRef(the_player);
        env->DeleteLocalRef(world);
        env->DeleteLocalRef(mc);
        return players;
    }

    jint size = env->CallIntMethod(player_list, mid_list_size);

    for (jint i = 0; i < size; i++) {
        jobject player = env->CallObjectMethod(player_list, mid_list_get, i);
        if (!player) continue;

        // Skip self
        if (env->IsSameObject(player, the_player)) {
            env->DeleteLocalRef(player);
            continue;
        }

        PlayerData data = {};

        if (fid_pos_x) data.pos_x = env->GetDoubleField(player, fid_pos_x);
        if (fid_pos_y) data.pos_y = env->GetDoubleField(player, fid_pos_y);
        if (fid_pos_z) data.pos_z = env->GetDoubleField(player, fid_pos_z);
        if (fid_last_pos_x) data.last_pos_x = env->GetDoubleField(player, fid_last_pos_x);
        if (fid_last_pos_y) data.last_pos_y = env->GetDoubleField(player, fid_last_pos_y);
        if (fid_last_pos_z) data.last_pos_z = env->GetDoubleField(player, fid_last_pos_z);
        if (fid_width) data.width = env->GetFloatField(player, fid_width);
        if (fid_height) data.height = env->GetFloatField(player, fid_height);
        if (mid_get_eye_height) data.eye_height = env->CallFloatMethod(player, mid_get_eye_height);
        if (mid_is_invisible) data.invisible = env->CallBooleanMethod(player, mid_is_invisible);

        data.has_team = detect_team_color(env, player, world, data.team_r, data.team_g, data.team_b);

        if (mid_is_on_same_team) {
            data.same_team = env->CallBooleanMethod(the_player, mid_is_on_same_team, player);
        }

        players.push_back(data);
        env->DeleteLocalRef(player);
    }

    env->DeleteLocalRef(player_list);
    env->DeleteLocalRef(the_player);
    env->DeleteLocalRef(world);
    env->DeleteLocalRef(mc);

    return players;
}

} // namespace minecraft
