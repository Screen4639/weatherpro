#version 330 core

// Lower the default precision to medium
precision mediump float;

uniform sampler1D uTexture;
uniform uint uDataMomentOffset;
uniform float uDataMomentScale;

uniform bool uCFPEnabled;

// Live, non-destructive appearance adjustments, applied strictly after the
// palette lookup below. 1.0 is the identity value for each; at identity,
// output is unchanged from the palette-only result.
uniform float uIntensity;
uniform float uContrast;
uniform float uBrightness;
uniform float uOpacity;

in float dataMoment;
in float cfpMoment;

layout (location = 0) out vec4 fragColor;

void main()
{
   float texCoord = (dataMoment - float(uDataMomentOffset)) / uDataMomentScale;

   if (uCFPEnabled && cfpMoment > 8u)
   {
      texCoord = texCoord - float(cfpMoment - 8u) / 2.0f;
   }

   fragColor = texture(uTexture, texCoord);

   // Post-LUT appearance adjustments. The palette color, threshold, and
   // underlying radar data are unaffected by anything below this point.
   float luminance = dot(fragColor.rgb, vec3(0.299, 0.587, 0.114));
   vec3  adjusted  = mix(vec3(luminance), fragColor.rgb, uIntensity);
   adjusted        = (adjusted - 0.5) * uContrast + 0.5;
   adjusted        = adjusted * uBrightness;

   fragColor.rgb = clamp(adjusted, 0.0, 1.0);
   fragColor.a   = clamp(fragColor.a * uOpacity, 0.0, 1.0);
}
