"""Ejecuta y verifica una corrida desde una solución inicial guardada."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from comun import ROOT, SLUG, SRC, close, read, solver

sys.path.insert(0, str(SRC))
from validar import evaluar


def main():
    modelos = {slug: nombre for nombre, slug in SLUG.items()}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("modelo", choices=modelos)
    parser.add_argument("instancia", type=Path)
    parser.add_argument("inicial", type=Path)
    parser.add_argument("salida", type=Path)
    parser.add_argument("--semilla-maestra", type=int, default=50_000_001)
    parser.add_argument("--segundos", type=int, default=596)
    parser.add_argument("--congelar-valoraciones", action="store_true",
                        help="Conservar la tabla inicial de Avance Residual o Inversión.")
    args = parser.parse_args()

    instancia = args.instancia.resolve()
    inicial = args.inicial.resolve()
    salida = args.salida.resolve()
    semilla = args.semilla_maestra + 100_000_000
    if not instancia.is_file() or not inicial.is_file():
        parser.error("Indica una instancia y una solución inicial existentes.")
    if salida.exists():
        parser.error("El directorio de salida debe ser nuevo.")
    if args.segundos <= 0:
        parser.error("El tiempo de búsqueda debe ser mayor que cero.")
    if args.semilla_maestra < 0 or semilla >= 2**32:
        parser.error("La semilla de búsqueda resultante debe caber en 32 bits.")
    if args.congelar_valoraciones and args.modelo == "b8":
        parser.error("D20-B8 ya ejecuta la búsqueda sin agente de desvíos.")

    trabajo = {
        "modelo": modelos[args.modelo],
        "instancia_archivo": instancia,
        "inicial": inicial,
        "semilla": semilla,
        "TS": args.segundos,
        "valoraciones_congeladas": args.congelar_valoraciones,
    }
    comando = solver(trabajo, salida)
    if not Path(comando[0]).is_file():
        parser.error("Compila los programas con herramientas/compilar.py.")

    entorno = {key: value for key, value in os.environ.items() if not key.startswith("TTP_")}
    entorno.update(LC_ALL="C", OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1", MKL_NUM_THREADS="1")
    subprocess.run(comando, cwd=ROOT, env=entorno, check=True, timeout=args.segundos + 4)

    resultado = read(salida / "resultado.json")
    inicio = evaluar(instancia, inicial)
    mejor = evaluar(instancia, salida / "mejor.txt")
    if not close(inicio["ganancia_final"], resultado["z_inicial"]):
        raise ValueError("La ganancia neta inicial difiere de la evaluación independiente.")
    if not close(mejor["ganancia_final"], resultado["z_mejor"]):
        raise ValueError("La mejor solución difiere de la evaluación independiente.")
    if args.congelar_valoraciones:
        selector = read(salida / "selector_resumen.json")
        if selector.get("valoraciones_congeladas") is not True or selector["actualizaciones"] != 0:
            raise ValueError("La corrida no conservó las valoraciones iniciales.")

    print(json.dumps({
        "modelo": trabajo["modelo"],
        "valoraciones_congeladas": args.congelar_valoraciones,
        "semilla_busqueda": semilla,
        "ganancia_neta": mejor["ganancia_final"],
        "peso": mejor["peso"],
    }, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
