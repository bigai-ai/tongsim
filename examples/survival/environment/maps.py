"""Scene coordinates are meters; sampling-map pixels use the scene calibration."""

from __future__ import annotations

import json
from pathlib import Path

import numpy as np
from PIL import Image

MAP_REGION_BOUNDS = {
    "Commercial Zone": {
        "scene_vertex": [(-100.0, -107.5), (-15.5, -63.0)],
        "color": (220, 38, 38),
    },
    "Medical Zone": {
        "scene_vertex": [(-100.0, -63.0), (-15.5, -16.25)],
        "color": (0, 137, 123),
    },
    "Residential Zone": {
        "scene_vertex": [(-2.0, -107.5), (51.5, -16.25)],
        "color": (33, 150, 243),
    },
    "Sports Zone": {
        "scene_vertex": [(-100.0, -9.0), (-11.0, 44.75)],
        "color": (124, 179, 66),
    },
    "Office Zone": {
        "scene_vertex": [(-11.0, -9.0), (58.5, 82.5)],
        "color": (142, 36, 170),
    },
    "Community Zone": {
        "scene_vertex": [(-100.0, 44.75), (-11.0, 82.5)],
        "color": (255, 111, 0),
    },
    "CarPark-North-Zone": {
        "scene_vertex": [(63.2, -107.5), (75.85, -13.75)],
        "color": (84, 110, 122),
    },
    "CarPark-South-Zone": {
        "scene_vertex": [(63.2, -13.75), (75.85, 62.5)],
        "color": (205, 145, 60),
    },
    "Store Zone": {
        "scene_vertex": [(75.85, -107.5), (100.0, -58.0)],
        "color": (199, 124, 255),
    },
    "Delivery Zone": {
        "scene_vertex": [(75.85, -58.0), (100.0, 9.5)],
        "color": (199, 0, 57),
    },
    "Education Zone": {
        "scene_vertex": [(75.85, 9.5), (100.0, 62.5)],
        "color": (0, 121, 107),
    },
    "Leisure Zone": {
        "scene_vertex": [(63.2, 62.5), (100.0, 107.5)],
        "color": (255, 138, 128),
    },
    "Middle-West-Road": {
        "scene_vertex": [(-100.0, -16.25), (-2.0, -9.0)],
        "color": (121, 134, 203),
    },
    "Middle-East-Road": {
        "scene_vertex": [(-2.0, -16.25), (63.2, -9.0)],
        "color": (255, 238, 88),
    },
    "Middle-North-Street": {
        "scene_vertex": [(-15.5, -107.5), (-2.0, -16.25)],
        "color": (0, 172, 193),
    },
    "South-East-Road": {
        "scene_vertex": [(-11.0, 82.5), (63.2, 107.5)],
        "color": (141, 110, 99),
    },
    "South-West-Road": {
        "scene_vertex": [(-100.0, 82.5), (-11.0, 107.5)],
        "color": (255, 241, 118),
    },
    "East-North-Street": {
        "scene_vertex": [(51.5, -107.5), (63.2, -16.25)],
        "color": (174, 213, 129),
    },
    "East-South-Street": {
        "scene_vertex": [(58.5, -9.0), (63.2, 82.5)],
        "color": (63, 81, 181),
    },
}


class SceneMap:
    def __init__(self, directory: Path) -> None:
        self.directory = directory
        self.coordinates: dict[str, np.ndarray] = {}
        self.areas = json.loads((directory / "areas.json").read_text(encoding="utf-8"))
        if not isinstance(self.areas, dict):
            raise ValueError("Map areas.json must be an object")

    def sampling_coordinates(self, area_id: str) -> np.ndarray:
        if area_id in self.coordinates:
            return self.coordinates[area_id]
        floor_one = self.directory / "1F.png"
        with Image.open(
            floor_one if floor_one.exists() else self.directory / "sampling.png"
        ) as image:
            pixels = np.array(image.convert("RGB"))
        color = np.array(self.areas[area_id]["color"], dtype=pixels.dtype)
        coordinates = np.argwhere(np.all(pixels == color, axis=2))
        if coordinates.size == 0:
            raise ValueError(f"No navigable sampling pixels for {area_id}")
        self.coordinates[area_id] = coordinates
        return coordinates

    def sample_pos(self, area_id: str, room: str = "") -> tuple[float, float, float]:
        """Sample a navigable position in meters, or use a room's fixed position.

        The bundled sampling map has 20 pixels per meter and its scene origin at
        pixel (2000, 2150). Room x/y values are pixels; room z values are meters.
        """
        if area_id not in self.areas:
            raise ValueError(f"Unknown area: {area_id}")
        area = self.areas[area_id]
        if room:
            try:
                x, y, z = area["rooms"][room]
            except (KeyError, TypeError, ValueError):
                raise ValueError(f"Unknown room {room!r} for {area_id}") from None
        else:
            coordinates = self.sampling_coordinates(area_id)
            y, x = coordinates[np.random.default_rng().integers(len(coordinates))]
            z = float(area.get("Floor", [0.54])[0]) + 0.44
        return (
            round(float(x) / 20.0 - 100.0, 2),
            round(float(y) / 20.0 - 107.5, 2),
            float(z),
        )

    def pos_to_area(self, pos: tuple[float, float, float]) -> str:
        """Return the venue containing pos, or its region/road if outside a venue."""
        if not isinstance(pos, tuple) or len(pos) != 3:
            raise TypeError("pos must be a tuple[float, float, float]")
        x, y = (float(pos[0]), float(pos[1]))
        for area_id, area in self.areas.items():
            vertex = area.get("scene_vertex")
            rects = _iter_rects(vertex)
            if not rects:
                continue
            if any(_contains_rect(rect, x, y) for rect in rects):
                return area_id
        for region_name, region_info in MAP_REGION_BOUNDS.items():
            region_vertex = region_info.get("scene_vertex")
            if _contains_rect(region_vertex, x, y):
                return region_name
        return "Path"


def _contains_rect(rect: list, px: float, py: float) -> bool:
    try:
        x1, y1 = (float(rect[0][0]), float(rect[0][1]))
        x2, y2 = (float(rect[1][0]), float(rect[1][1]))
    except (TypeError, ValueError, IndexError):
        return False
    x_min, x_max = (x1, x2) if x1 <= x2 else (x2, x1)
    y_min, y_max = (y1, y2) if y1 <= y2 else (y2, y1)
    return x_min <= px <= x_max and y_min <= py <= y_max


def _iter_rects(vertex: list) -> list[list]:
    if not isinstance(vertex, list) or len(vertex) < 2:
        return []
    if isinstance(vertex[0][0], int | float):
        return [vertex]
    return [rect for rect in vertex if isinstance(rect, list) and len(rect) >= 2]
