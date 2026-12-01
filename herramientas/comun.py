from datetime import datetime
import hashlib
import json
import math
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "mi_codigo_a_mano"
BUILD = ROOT / "build"
MODELS = ("D20-B8", "Avance Residual", "Inversion")
PROFILES = {"D20-B8": "off", "Avance Residual": "avance_residual", "Inversion": "inversion_mochila"}
SLUG = {"D20-B8": "b8", "Avance Residual": "residual", "Inversion": "inversion"}
CONFIG = ROOT / "datos/D20.txt"


def now():
    return datetime.now().astimezone().isoformat()


def sha(file):
    with Path(file).open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def read(file):
    return json.loads(Path(file).read_text(encoding="utf-8-sig"))


def dump(file, value):
    file = Path(file)
    temp = file.with_suffix(file.suffix + ".tmp")
    with temp.open("w", encoding="utf-8") as stream:
        json.dump(value, stream, indent=2, ensure_ascii=False, allow_nan=False)
        stream.write("\n")
        stream.flush()
        os.fsync(stream.fileno())
    temp.replace(file)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def close(a, b):
    return math.isclose(a, b, abs_tol=1e-6, rel_tol=2e-11)


def executable(name):
    return BUILD / (name + (".exe" if os.name == "nt" else ""))


def bank():
    data = read(ROOT / "datos/banco.json")
    require(data["semillas"]["evaluacion_final"] == list(range(50000001, 50000011)), "Banco de semillas distinto")
    expected = {f"{i}-{p}" for i in ("a280", "fnl4461", "pla33810") for p in ("BSC01", "USW01", "U01")}
    require(len(data["instancias"]) == 9 and {i["instancia"] for i in data["instancias"]} == expected,
            "Conjunto de instancias distinto")
    require((data["segundos_TS"], data["limite_pared"], data["construccion_imputada"]) == (596, 600, 0),
            "Protocolo de tiempo distinto")
    require(sha(CONFIG) == data["config_sha256"], "Perfil D20 modificado")
    for instance in data["instancias"]:
        require(math.isfinite(instance["construccion_s_original"]) and instance["construccion_s_original"] > 0,
                "Falta el tiempo documentado de construcción de la inicial")
        for field, digest in (("instancia_archivo", "instancia_sha256"), ("inicial", "inicial_sha256"),
                              ("tour", "tour_sha256")):
            require(sha(ROOT / instance[field]) == instance[digest], f'{instance["instancia"]} {field} modificado')
    return data


def solver(job, output):
    model = job["modelo"]
    name = "b8" if model == "D20-B8" else "aprendices"
    command = [executable(name), "padre", ROOT / job["instancia_archivo"], ROOT / job["inicial"],
               output, job["semilla"], f'{job["TS"]:.1f}', CONFIG, "-", 0, 30, 0, 0, "bloques8", "off", "off", 0]
    if name == "aprendices":
        command.append(PROFILES[model])
        if job.get("valoraciones_congeladas", False):
            command.append("--congelar-valoraciones")
    return list(map(str, command))


def python_command(script, *arguments):
    return [sys.executable, "-B", str(ROOT / "herramientas" / script), *map(str, arguments)]
