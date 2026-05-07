package org.polyfrost.teamcolorhitbox.config;

import cc.polyfrost.oneconfig.config.annotations.Slider;
import cc.polyfrost.oneconfig.config.Config;
import cc.polyfrost.oneconfig.config.annotations.Switch;
import cc.polyfrost.oneconfig.config.data.Mod;
import cc.polyfrost.oneconfig.config.data.ModType;
import cc.polyfrost.oneconfig.config.data.OptionSize;
import org.polyfrost.teamcolorhitbox.TeamColorHitbox;

public class ModConfig extends Config {

    @Switch(
            name = "Team Color Hitboxes",
            size = OptionSize.DUAL
    )
    public static boolean teamHitboxes = false;

    @Slider(
            name = "Hitbox Line Width",
            min = 1, max = 5,
            step = 1
    )
    public static int hitboxLineWidth = 2;

    @Slider(
            name = "Hitbox Opacity (%)",
            min = 10, max = 100,
            step = 5
    )
    public static int hitboxOpacity = 75;

    @Switch(
            name = "Show Hitbox Through Walls"
    )
    public static boolean hitboxThroughWalls = false;

    @Switch(
            name = "Show Own Team Hitbox"
    )
    public static boolean hitboxShowOwnTeam = true;

    @Switch(
            name = "Show Invisible Players"
    )
    public static boolean hitboxShowInvisible = false;

    @Switch(
            name = "Eye Line"
    )
    public static boolean hitboxEyeLine = true;

    @Switch(
            name = "Filled Hitbox"
    )
    public static boolean hitboxFilled = false;

    @Slider(
            name = "Fill Opacity (%)",
            min = 5, max = 50,
            step = 5
    )
    public static int hitboxFillOpacity = 20;

    public ModConfig() {
        super(new Mod(TeamColorHitbox.NAME, ModType.UTIL_QOL), TeamColorHitbox.MODID + ".json");
        initialize();
        addDependency("hitboxLineWidth", "teamHitboxes");
        addDependency("hitboxOpacity", "teamHitboxes");
        addDependency("hitboxThroughWalls", "teamHitboxes");
        addDependency("hitboxShowOwnTeam", "teamHitboxes");
        addDependency("hitboxShowInvisible", "teamHitboxes");
        addDependency("hitboxEyeLine", "teamHitboxes");
        addDependency("hitboxFilled", "teamHitboxes");
        addDependency("hitboxFillOpacity", "hitboxFilled");
    }
}
