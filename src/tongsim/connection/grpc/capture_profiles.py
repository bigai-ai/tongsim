"""Per-camera Lumen profiles; none of these changes global scalability CVars."""

_PROFILES = {
    "legacy": {
        "lumen_surface_cache_scale": 1.0,
        "disable_motion_blur": False,
        "disable_depth_of_field": False,
        "gpu_bgra8_readback": False,
    },
    "balanced": {
        "lumen_surface_cache_scale": 0.5,
        "lumen_scene_lighting_quality": 1.0,
        "lumen_final_gather_quality": 1.0,
        "lumen_reflection_quality": 1.0,
        "disable_motion_blur": True,
        "disable_depth_of_field": True,
        "gpu_bgra8_readback": True,
    },
    "performance": {
        "lumen_surface_cache_scale": 0.5,
        "lumen_scene_lighting_quality": 0.5,
        "lumen_final_gather_quality": 0.5,
        "lumen_reflection_quality": 0.5,
        "disable_motion_blur": True,
        "disable_depth_of_field": True,
        "gpu_bgra8_readback": True,
    },
}


def camera_performance_profile(name: str = "performance") -> dict[str, float | bool]:
    """Return an independent parameter dictionary. GI/reflections stay Lumen."""
    try:
        return dict(_PROFILES[name])
    except KeyError as error:
        raise ValueError(f"Unknown camera profile {name!r}; expected {', '.join(_PROFILES)}") from error
