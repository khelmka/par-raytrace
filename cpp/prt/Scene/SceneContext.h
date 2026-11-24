#pragma once

namespace prt {
struct SceneContext {
  // maximum number of bounces
  int depthLimit = 6;
  // number of samples, mainly for path tracers
  int sampleCount = 1;

  // consider skybox colors in output
  bool flagSimulateAmbientLight = true;
  // consider incident lights. period
  bool flagSimulateIncidentLights = true;
  // consider incident lights for diffuse reflection
  bool flagSimulateIncidentLightDiffuseReflection = true;
  // consider incident lights for specular reflection
  bool flagSimulateIncidentLightSpecularReflection = true;

  // consider material emissive colors in output
  bool flagSimulateEmissiveLight = true;
  // consider material albedo colors in output
  bool flagSimulateAlbedoLight = true;

  // perform reflections
  bool flagSimulateReflections = true;
  // perform the refraction calculations
  bool flagSimulateRefractions = false;

  // [debug] show task index
  bool flagShowTaskIndex = false;

  // [debug] show hit test
  bool flagShowHitTest = false;

  // [debug] output normals as colors
  bool flagShowNormals = false;

  bool flagShowDepth = false;

  bool flagShowDotProduct = false;

  // eg. k_a
  float ambientLightMultiplier = 0.25f;
  // eg. k_e
  float emissiveLightMultiplier = 0.25f;
  // eg. k_d
  float diffuseReflectionMultiplier = 0.75f;
  // eg. k_s
  float specularReflectionMultiplier = 0.35f;
  // eg. k_r
  float reflectionMultiplier = 0.5f;
  // eg. k_t
  float refractionMultiplier = 0.5f;

  // eg. n
  float power = 100.f;

  glm::vec3 environmentColor = glm::vec3(0.1f, 0.1f, 0.1f);
};
}  // namespace prt