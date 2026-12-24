package ps4.fabric;

import org.spongepowered.asm.mixin.Mixin;
import org.spongepowered.asm.mixin.injection.*;
import org.spongepowered.asm.mixin.injection.callback.CallbackInfoReturnable;

/** Même correction que ps4.forge.Allegement, pour Fabric : morceaux proches refaits par les fils dédiés (RenderGlobal.isPositionInRenderChunk). */
@Mixin(targets = "net.minecraft.class_530", remap = false)
public class Morceaux {
    @Inject(method = "method_9900", at = @At("HEAD"), cancellable = true, remap = false)
    private void ps4$proche(CallbackInfoReturnable<Boolean> r) { if (!"principal".equals(System.getProperty("ps4.blocs"))) r.setReturnValue(false); }
}
