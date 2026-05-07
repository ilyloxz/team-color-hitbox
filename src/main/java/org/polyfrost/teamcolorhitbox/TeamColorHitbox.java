package org.polyfrost.teamcolorhitbox;

import net.minecraftforge.common.MinecraftForge;
import net.minecraftforge.fml.common.Mod;
import net.minecraftforge.fml.common.event.FMLInitializationEvent;
import org.polyfrost.teamcolorhitbox.config.ModConfig;
import org.polyfrost.teamcolorhitbox.render.TeamHitboxRenderer;

@Mod(modid = TeamColorHitbox.MODID, name = TeamColorHitbox.NAME, version = TeamColorHitbox.VERSION)
public class TeamColorHitbox {

    public static final String MODID = "@ID@";
    public static final String NAME = "@NAME@";
    public static final String VERSION = "@VER@";
    public static ModConfig config;

    @Mod.EventHandler
    public void onInit(FMLInitializationEvent event) {
        MinecraftForge.EVENT_BUS.register(this);
        MinecraftForge.EVENT_BUS.register(new TeamHitboxRenderer());
        config = new ModConfig();
    }
}
