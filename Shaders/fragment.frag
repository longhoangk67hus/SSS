#version 400

in vec3 vertexNormal;
in vec3 lightDir;
in vec3 vertexCameraNormal;
in vec3 camDir;
in vec4 vertexLightCoord;
in float vertexLightDist;
in vec2 vertexUV;
in mat3 TBN;

out vec4 frag_colour;

uniform sampler2D texDepth;
uniform sampler2D texShadow;

// Texture Maps
uniform sampler2D u_albedoMap;
uniform bool u_hasAlbedoMap;
uniform sampler2D u_normalMap;
uniform bool u_hasNormalMap;

// SSS Params
uniform float intensity;
uniform float thicknessScale;
uniform vec3 u_materialColor; // Màu bề mặt vật liệu: #00A86B (jade đậm)
uniform vec3 u_sssColor;      // Màu ánh sáng tán xạ: #a8c040 (jade vàng)
uniform bool u_enableSSS;     // Bật/tắt hiệu ứng SSS


void main() {
  float bias = 0.0005;
  float visibility = 1.0f;
  visibility = mix(0.0, 1.0, ceil(texture(texShadow, vertexLightCoord.xy).z - vertexLightCoord.z + bias));

  float hitShadowDist = texture(texDepth, vertexLightCoord.xy).x;
  float scatDistance  = vertexLightDist - hitShadowDist;
  float scatPower     = exp(-max(0.0, scatDistance) * thicknessScale) * intensity;

  // Màu bề mặt: dùng texture nếu có, ngược lại dùng u_materialColor (#00A86B)
  vec3 materialColor = u_hasAlbedoMap ? texture(u_albedoMap, vertexUV).rgb : u_materialColor;

  // Xử lý Normal Map
  vec3 N = normalize(vertexNormal);
  if (u_hasNormalMap) {
      vec3 normalMapValue = texture(u_normalMap, vertexUV).rgb;
      // Chuyển từ [0, 1] sang [-1, 1]
      normalMapValue = normalize(normalMapValue * 2.0 - 1.0);
      N = normalize(TBN * normalMapValue);
  }

  // ---- Ánh sáng trực tiếp ----
  vec3 L = normalize(lightDir);
  float diffuse = max(dot(N, L), 0.0);
  vec3 directLight = materialColor * diffuse;

  // ---- Ánh sáng tán xạ SSS ----
  vec3 sssLight = vec3(0.0);
  if (u_enableSSS) {
      // Chỉ cộng ánh sáng tán xạ (màu jade vàng) vào những vùng khuất sáng trực tiếp
      sssLight = u_sssColor * scatPower * (1.0 - diffuse);
  }

  // Thêm một chút ambient để model không bị đen hoàn toàn ở chỗ không có SSS
  vec3 ambient = materialColor * 0.1;

  // Kết hợp
  vec3 finalColor = directLight + sssLight + ambient;

  frag_colour = vec4(finalColor, u_enableSSS ? 1.0 : 0.0);
}

