import argparse
from concurrent.futures import ThreadPoolExecutor
import os
import platform
import shutil
import subprocess

from comun import BUILD, ROOT, SRC, dump, executable, require, sha

EXP = SRC / "experimentos"
WRAPS = ["-Wl,--wrap=_ZNSt6chrono3_V212steady_clock3nowEv", "-Wl,--wrap=_Z15activar_tresoptddd"]


def sources():
    return sorted(p for p in SRC.rglob("*") if p.suffix in (".cpp", ".h", ".inc")) + [
        ROOT / "portabilidad/reloj_linux.cpp",
    ]


def fingerprint():
    return {p.relative_to(ROOT).as_posix(): sha(p) for p in sources()}


def build(cxx, jobs):
    compiler = shutil.which(cxx)
    require(compiler is not None, f"Compilador no encontrado: {cxx}")
    BUILD.mkdir(exist_ok=True)
    windows = os.name == "nt"
    common = sorted(p for p in (SRC / "cpp").glob("*.cpp"))
    common += [EXP / "objetos_b8/mochila_local.cpp",
               EXP / "objetos_b8/reloj_qpc.cpp" if windows else ROOT / "portabilidad/reloj_linux.cpp"]
    b8 = EXP / "explora_rl8/credito.cpp"
    learned = EXP / "nocturna_rl_b8/credito.cpp"
    flags = ["-std=c++17", "-O2", "-ffp-contract=off", "-fno-fast-math"]
    includes = ["-I" + str(p) for p in (SRC / "cpp", EXP / "credito_pg_b8", EXP / "explora_rl8")]

    def compile_one(source):
        obj = BUILD / (source.parent.name + "_" + source.stem + ".o")
        result = subprocess.run([compiler, *flags, *includes, "-MMD", "-c", str(source), "-o", str(obj)],
                                capture_output=True, timeout=180)
        obj.with_suffix(".log").write_bytes(result.stderr)
        require(result.returncode == 0, result.stderr.decode(errors="replace"))
        return obj

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        objects = list(pool.map(compile_one, [*common, b8, learned]))
    commands = {}
    for name, entry in zip(("b8", "aprendices"), objects[-2:], strict=True):
        output = executable(name)
        command = [compiler, *(["-static"] if windows else []), *WRAPS,
                   *map(str, [entry, *objects[:-2]]), "-o", str(output)]
        subprocess.run(command, check=True, timeout=180)
        commands[name] = command
    version = subprocess.check_output([compiler, "--version"], text=True).splitlines()[0]
    dump(BUILD / "compilacion.json", {
        "plataforma": platform.system(), "compilador": version, "flags": flags, "enlace": commands,
        "fuentes": fingerprint(), "binarios": {n: sha(executable(n)) for n in commands},
    })
    print(f"Compilados B8 y aprendices ({version})", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    build(args.cxx, args.jobs)
