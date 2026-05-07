package org.polyfrost.teamcolorhitbox.render;

import net.minecraft.client.Minecraft;
import net.minecraft.client.renderer.GlStateManager;
import net.minecraft.client.renderer.Tessellator;
import net.minecraft.client.renderer.WorldRenderer;
import net.minecraft.client.renderer.vertex.DefaultVertexFormats;
import net.minecraft.entity.player.EntityPlayer;
import net.minecraft.item.ItemArmor;
import net.minecraft.item.ItemStack;
import net.minecraft.scoreboard.ScorePlayerTeam;
import net.minecraft.scoreboard.Scoreboard;
import net.minecraft.util.AxisAlignedBB;
import net.minecraftforge.client.event.RenderWorldLastEvent;
import net.minecraftforge.fml.common.eventhandler.SubscribeEvent;
import org.lwjgl.opengl.GL11;
import org.polyfrost.teamcolorhitbox.config.ModConfig;

import java.awt.Color;
import java.util.HashMap;
import java.util.Map;

public class TeamHitboxRenderer {

    private static final Map<Character, Color> COLOR_CODE_MAP = new HashMap<>();

    static {
        COLOR_CODE_MAP.put('0', new Color(0, 0, 0));           // Black
        COLOR_CODE_MAP.put('1', new Color(0, 0, 170));         // Dark Blue
        COLOR_CODE_MAP.put('2', new Color(0, 170, 0));         // Dark Green
        COLOR_CODE_MAP.put('3', new Color(0, 170, 170));       // Dark Aqua
        COLOR_CODE_MAP.put('4', new Color(170, 0, 0));         // Dark Red
        COLOR_CODE_MAP.put('5', new Color(170, 0, 170));       // Dark Purple
        COLOR_CODE_MAP.put('6', new Color(255, 170, 0));       // Gold
        COLOR_CODE_MAP.put('7', new Color(170, 170, 170));     // Gray
        COLOR_CODE_MAP.put('8', new Color(85, 85, 85));        // Dark Gray
        COLOR_CODE_MAP.put('9', new Color(85, 85, 255));       // Blue
        COLOR_CODE_MAP.put('a', new Color(85, 255, 85));       // Green
        COLOR_CODE_MAP.put('b', new Color(85, 255, 255));      // Aqua
        COLOR_CODE_MAP.put('c', new Color(255, 85, 85));       // Red
        COLOR_CODE_MAP.put('d', new Color(255, 85, 255));      // Light Purple
        COLOR_CODE_MAP.put('e', new Color(255, 255, 85));      // Yellow
        COLOR_CODE_MAP.put('f', new Color(255, 255, 255));     // White
    }

    @SubscribeEvent
    public void onRenderWorldLast(RenderWorldLastEvent event) {
        if (!ModConfig.teamHitboxes) return;

        Minecraft mc = Minecraft.getMinecraft();
        if (mc.theWorld == null || mc.thePlayer == null) return;

        float partialTicks = event.partialTicks;

        double cx = mc.getRenderManager().viewerPosX;
        double cy = mc.getRenderManager().viewerPosY;
        double cz = mc.getRenderManager().viewerPosZ;

        for (EntityPlayer player : mc.theWorld.playerEntities) {
            if (player == mc.thePlayer) continue;
            if (player.isInvisible() && !ModConfig.hitboxShowInvisible) continue;

            Color teamColor = getTeamColor(player);
            if (teamColor == null) continue;

            if (!ModConfig.hitboxShowOwnTeam && isSameTeam(mc.thePlayer, player)) continue;

            double x = player.lastTickPosX + (player.posX - player.lastTickPosX) * partialTicks;
            double y = player.lastTickPosY + (player.posY - player.lastTickPosY) * partialTicks;
            double z = player.lastTickPosZ + (player.posZ - player.lastTickPosZ) * partialTicks;

            float halfWidth = player.width / 2.0f;
            float height = player.height;

            AxisAlignedBB bb = new AxisAlignedBB(
                    x - halfWidth - cx, y - cy, z - halfWidth - cz,
                    x + halfWidth - cx, y + height - cy, z + halfWidth - cz
            );

            float r = teamColor.getRed() / 255.0f;
            float g = teamColor.getGreen() / 255.0f;
            float b = teamColor.getBlue() / 255.0f;
            float alpha = ModConfig.hitboxOpacity / 100.0f;

            drawHitbox(bb, r, g, b, alpha, ModConfig.hitboxLineWidth);

            if (ModConfig.hitboxFilled) {
                float fillAlpha = ModConfig.hitboxFillOpacity / 100.0f;
                drawFilledBox(bb, r, g, b, fillAlpha);
            }

            if (ModConfig.hitboxEyeLine) {
                float eyeHeight = player.getEyeHeight();
                double eyeY = y + eyeHeight - cy;
                drawEyeLine(bb.minX, eyeY, bb.minZ, bb.maxX, eyeY, bb.maxZ, r, g, b, alpha, ModConfig.hitboxLineWidth);
            }
        }
    }

    /**
     * Determines the team color for a player using multiple detection methods:
     * 1. Scoreboard team color prefix
     * 2. Leather armor color
     * 3. Display name color
     * Returns null if no team is detected.
     */
    public static Color getTeamColor(EntityPlayer player) {
        Minecraft mc = Minecraft.getMinecraft();

        if (mc.theWorld != null) {
            Scoreboard scoreboard = mc.theWorld.getScoreboard();
            ScorePlayerTeam team = scoreboard.getPlayersTeam(player.getName());
            if (team != null) {
                String prefix = team.getColorPrefix();
                if (prefix != null && !prefix.isEmpty()) {
                    Color color = parseColorFromPrefix(prefix);
                    if (color != null) return color;
                }
            }
        }

        Color armorColor = getArmorColor(player);
        if (armorColor != null) return armorColor;

        Color nameColor = getNameColor(player);
        if (nameColor != null) return nameColor;

        return null;
    }

    private static Color parseColorFromPrefix(String prefix) {
        for (int i = prefix.length() - 1; i >= 1; i--) {
            if (prefix.charAt(i - 1) == '\u00a7') {
                char code = Character.toLowerCase(prefix.charAt(i));
                Color color = COLOR_CODE_MAP.get(code);
                if (color != null) return color;
            }
        }
        return null;
    }

    private static Color getArmorColor(EntityPlayer player) {
        for (int slot = 0; slot < 4; slot++) {
            ItemStack armorStack = player.getCurrentArmor(slot);
            if (armorStack != null && armorStack.getItem() instanceof ItemArmor) {
                ItemArmor armor = (ItemArmor) armorStack.getItem();
                if (armor.getArmorMaterial() == ItemArmor.ArmorMaterial.LEATHER) {
                    int colorInt = armor.getColor(armorStack);
                    if (colorInt != 10511680) {
                        return new Color(colorInt);
                    }
                }
            }
        }
        return null;
    }

    private static Color getNameColor(EntityPlayer player) {
        String displayName = player.getDisplayName().getFormattedText();
        if (displayName.length() >= 2 && displayName.charAt(0) == '\u00a7') {
            char code = Character.toLowerCase(displayName.charAt(1));
            return COLOR_CODE_MAP.get(code);
        }
        return null;
    }

    private static boolean isSameTeam(EntityPlayer localPlayer, EntityPlayer otherPlayer) {
        return localPlayer.isOnSameTeam(otherPlayer);
    }

    private static void drawHitbox(AxisAlignedBB bb, float r, float g, float b, float a, float lineWidth) {
        GlStateManager.pushMatrix();
        GlStateManager.disableTexture2D();
        GlStateManager.enableBlend();
        GlStateManager.disableLighting();
        GlStateManager.disableAlpha();
        GlStateManager.tryBlendFuncSeparate(770, 771, 1, 0);
        GL11.glLineWidth(lineWidth);

        if (ModConfig.hitboxThroughWalls) {
            GlStateManager.disableDepth();
        }

        Tessellator tessellator = Tessellator.getInstance();
        WorldRenderer wr = tessellator.getWorldRenderer();

        // Bottom face
        wr.begin(GL11.GL_LINE_STRIP, DefaultVertexFormats.POSITION_COLOR);
        wr.pos(bb.minX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        tessellator.draw();

        // Top face
        wr.begin(GL11.GL_LINE_STRIP, DefaultVertexFormats.POSITION_COLOR);
        wr.pos(bb.minX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        tessellator.draw();

        // Vertical edges
        wr.begin(GL11.GL_LINES, DefaultVertexFormats.POSITION_COLOR);
        wr.pos(bb.minX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        tessellator.draw();

        if (ModConfig.hitboxThroughWalls) {
            GlStateManager.enableDepth();
        }

        GlStateManager.enableAlpha();
        GlStateManager.enableTexture2D();
        GlStateManager.disableBlend();
        GlStateManager.enableLighting();
        GlStateManager.popMatrix();
    }

    private static void drawFilledBox(AxisAlignedBB bb, float r, float g, float b, float a) {
        GlStateManager.pushMatrix();
        GlStateManager.disableTexture2D();
        GlStateManager.enableBlend();
        GlStateManager.disableLighting();
        GlStateManager.disableAlpha();
        GlStateManager.disableCull();
        GlStateManager.tryBlendFuncSeparate(770, 771, 1, 0);

        if (ModConfig.hitboxThroughWalls) {
            GlStateManager.disableDepth();
        }

        Tessellator tessellator = Tessellator.getInstance();
        WorldRenderer wr = tessellator.getWorldRenderer();

        wr.begin(GL11.GL_QUADS, DefaultVertexFormats.POSITION_COLOR);

        // Bottom face
        wr.pos(bb.minX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();

        // Top face
        wr.pos(bb.minX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();

        // North face
        wr.pos(bb.minX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();

        // South face
        wr.pos(bb.minX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();

        // West face
        wr.pos(bb.minX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.minX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();

        // East face
        wr.pos(bb.maxX, bb.minY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.minZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.maxY, bb.maxZ).color(r, g, b, a).endVertex();
        wr.pos(bb.maxX, bb.minY, bb.maxZ).color(r, g, b, a).endVertex();

        tessellator.draw();

        if (ModConfig.hitboxThroughWalls) {
            GlStateManager.enableDepth();
        }

        GlStateManager.enableCull();
        GlStateManager.enableAlpha();
        GlStateManager.enableTexture2D();
        GlStateManager.disableBlend();
        GlStateManager.enableLighting();
        GlStateManager.popMatrix();
    }

    private static void drawEyeLine(double minX, double y, double minZ, double maxX, double eyeY, double maxZ,
                                     float r, float g, float b, float a, float lineWidth) {
        GlStateManager.pushMatrix();
        GlStateManager.disableTexture2D();
        GlStateManager.enableBlend();
        GlStateManager.disableLighting();
        GlStateManager.disableAlpha();
        GlStateManager.tryBlendFuncSeparate(770, 771, 1, 0);
        GL11.glLineWidth(lineWidth);

        if (ModConfig.hitboxThroughWalls) {
            GlStateManager.disableDepth();
        }

        Tessellator tessellator = Tessellator.getInstance();
        WorldRenderer wr = tessellator.getWorldRenderer();

        wr.begin(GL11.GL_LINE_STRIP, DefaultVertexFormats.POSITION_COLOR);
        wr.pos(minX, y, minZ).color(r, g, b, a).endVertex();
        wr.pos(maxX, y, minZ).color(r, g, b, a).endVertex();
        wr.pos(maxX, y, maxZ).color(r, g, b, a).endVertex();
        wr.pos(minX, y, maxZ).color(r, g, b, a).endVertex();
        wr.pos(minX, y, minZ).color(r, g, b, a).endVertex();
        tessellator.draw();

        if (ModConfig.hitboxThroughWalls) {
            GlStateManager.enableDepth();
        }

        GlStateManager.enableAlpha();
        GlStateManager.enableTexture2D();
        GlStateManager.disableBlend();
        GlStateManager.enableLighting();
        GlStateManager.popMatrix();
    }
}
