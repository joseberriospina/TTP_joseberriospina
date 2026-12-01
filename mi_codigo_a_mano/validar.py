"""Evaluador independiente: vuelve a leer la instancia y la solucion guardada."""
import argparse
import json
import math
import re
from pathlib import Path


def version_con_reubicacion(resumen):
    return resumen.get("version") in ("fija_v16_reubicacion", "fija_v17_reubicacion_geografica",
                                       "fija_v18_politica_memorias")


def politica_memorias(resumen):
    """Exige una politica declarada y consistente para la version configurable."""
    if resumen.get("version") != "fija_v18_politica_memorias":
        parametros = resumen.get("parametros", {})
        if any(campo in resumen or isinstance(parametros, dict) and campo in parametros
               for campo in ("reloj_tabu", "atributo_ruta")):
            raise ValueError("Una politica configurable de memorias requiere la version v18")
        return "global", "dos_aristas"
    parametros = resumen.get("parametros")
    if not isinstance(parametros, dict):
        raise ValueError("Faltan parametros de politica de memorias")
    opciones = {"reloj_tabu": ("global", "componente"),
               "atributo_ruta": ("dos_aristas", "una_arista")}
    for campo, permitidos in opciones.items():
        valor = resumen.get(campo)
        if type(valor) is not str or valor not in permitidos:
            raise ValueError("Politica de memorias incorrecta: " + campo)
        if type(parametros.get(campo)) is not str or parametros[campo] != valor:
            raise ValueError("Politica de memorias anidada inconsistente: " + campo)
    esperado = ("al_menos_una_arista_registrada" if resumen["atributo_ruta"] == "una_arista"
                else "al_menos_dos_aristas_quitadas")
    if resumen.get("atributo_tabu_ruta") != esperado:
        raise ValueError("Atributo tabu de ruta incompatible con la politica declarada")
    envejecimiento = ("iteraciones_globales" if resumen["reloj_tabu"] == "global"
                     else "movimiento_componente_o_escape_sin_admisibles")
    if resumen.get("envejecimiento_tabu") != envejecimiento:
        raise ValueError("Envejecimiento tabu incompatible con la politica declarada")
    return resumen["reloj_tabu"], resumen["atributo_ruta"]


def comprobar_contadores_memorias(resumen):
    """Comprueba identidades nominales, incluso cuando una cola tiene largo cero."""
    reloj, _ = politica_memorias(resumen)
    if resumen.get("version") != "fija_v18_politica_memorias":
        return
    def entero(campo):
        valor = resumen.get(campo)
        if type(valor) is not int or valor < 0:
            raise ValueError("Contador de memorias incorrecto: " + campo)
        return valor
    iteraciones = entero("iteraciones")
    for componente in ("ruta", "items"):
        avances = entero("avances_memoria_" + componente)
        escapes = entero("escapes_memoria_" + componente)
        inserciones = entero("inserciones_memoria_" + componente)
        movimientos = entero("movimientos_" + componente)
        if inserciones != movimientos or avances > iteraciones or inserciones > iteraciones:
            raise ValueError("Inserciones o avances de memoria incoherentes: " + componente)
        if reloj == "global":
            if avances != iteraciones or escapes != 0:
                raise ValueError("Reloj global con avances o escapes incoherentes: " + componente)
        else:
            if avances != inserciones + escapes:
                raise ValueError("Reloj por componente con avances incoherentes: " + componente)
            examinados = entero("evaluaciones_" + componente)
            if componente == "items":
                examinados += entero("inviables")
            if escapes + inserciones > examinados:
                raise ValueError("Escapes sin suficientes candidatos examinados: " + componente)


def operadores_candidatos(resumen):
    operadores = ("2opt", "bitflip", "intercambio")
    if (version_con_reubicacion(resumen)
            or any("reubicacion" in resumen.get(campo, {}) for campo in (
                "estadisticas_candidatos", "estadisticas_movimientos"))):
        operadores += ("reubicacion",)
    return operadores


def comprobar_parametros_reubicacion(resumen):
    campos = {"muestras_reubicaciones": 0, "longitud_reubicacion": 1}
    geografica = resumen.get("version") in ("fija_v17_reubicacion_geografica", "fija_v18_politica_memorias")
    if geografica or "muestras_geograficas_reubicacion" in resumen:
        campos["muestras_geograficas_reubicacion"] = 0
    if not version_con_reubicacion(resumen) and not any(k in resumen for k in campos):
        return
    for campo, minimo in campos.items():
        valor = resumen.get(campo)
        if type(valor) is not int or valor < minimo:
            raise ValueError("Parametro de reubicacion incorrecto: " + campo)
        parametros = resumen.get("parametros", {})
        if version_con_reubicacion(resumen) and (
                not isinstance(parametros, dict) or campo not in parametros):
            raise ValueError("Falta parametro anidado de reubicacion: " + campo)
        if isinstance(parametros, dict) and campo in parametros and (
                type(parametros[campo]) is not int or parametros[campo] != valor):
            raise ValueError("Reubicacion inconsistente entre resumen y parametros: " + campo)
    if ("muestras_geograficas_reubicacion" in campos
            and resumen["muestras_geograficas_reubicacion"] > resumen["muestras_reubicaciones"]):
        raise ValueError("La cuota geografica supera las muestras de reubicacion")
    if (version_con_reubicacion(resumen) and resumen.get("version") != "fija_v18_politica_memorias"
            and resumen.get("atributo_tabu_ruta") != "al_menos_dos_aristas_quitadas"):
        raise ValueError("Atributo tabu de ruta incompatible con reubicacion")
    if geografica and resumen.get("evaluador_busqueda") != "tramos_exactos_ruta_y_recorrido_completo_kp":
        raise ValueError("Evaluador incompatible con reubicacion geografica")
    politica_memorias(resumen)


def modo_desempate(resumen):
    """Conserva el primer máximo en corridas anteriores sin este metadato."""
    modo = resumen.get("desempate", "primero")
    if modo not in ("primero", "aleatorio"):
        raise ValueError("Modo de desempate desconocido")
    parametros = resumen.get("parametros", {})
    if isinstance(parametros, dict) and "desempate" in parametros:
        anidado = parametros["desempate"]
        if anidado not in ("primero", "aleatorio"):
            raise ValueError("Modo de desempate desconocido en parámetros")
        if "desempate" in resumen and modo != anidado:
            raise ValueError("Desempate inconsistente entre resumen y parámetros")
    return modo


def orientacion_inicial(resumen):
    cantidad = resumen.get("orientaciones_probadas", 1)
    elegida = resumen.get("orientacion_elegida", "original")
    if type(cantidad) is not int or cantidad not in (1, 2):
        raise ValueError("Cantidad de orientaciones incorrecta")
    if elegida not in ("original", "inversa") or (cantidad == 1 and elegida != "original"):
        raise ValueError("Orientacion inicial inconsistente")
    parametros = resumen.get("parametros", {})
    if isinstance(parametros, dict) and "orientaciones" in parametros:
        if parametros["orientaciones"] != ("ambas" if cantidad == 2 else "original"):
            raise ValueError("Orientaciones inconsistentes entre resumen y parametros")
    return cantidad, elegida


def comprobar_orientacion(ruta_clk, prefijo, resumen):
    cantidad, elegida = orientacion_inicial(resumen)
    n = resumen["ciudades"]
    datos = list(map(int, Path(ruta_clk).read_text(encoding="utf-8-sig").split()))
    if len(datos) != n + 1 or datos[0] != n or sorted(datos[1:]) != list(range(n)):
        raise ValueError("Tour CLK incompleto o invalido")
    original = datos[1:]
    inicio = original.index(0)
    original = original[inicio:] + original[:inicio]
    esperado = original if elegida == "original" else original[:1] + original[:0:-1]
    tour, _ = leer_solucion(str(prefijo) + ".inicial.txt", n)
    if tour != [ciudad + 1 for ciudad in esperado]:
        raise ValueError("La solucion inicial no corresponde a la orientacion declarada del tour CLK")
    return {"orientaciones_probadas": cantidad, "orientacion_elegida": elegida,
            "tour_contrastado_con_clk": True}


def leer_instancia(ruta):
    lineas = Path(ruta).read_text(encoding="utf-8-sig").splitlines()
    if any('\0' in linea for linea in lineas):
        raise ValueError('La instancia contiene bytes nulos')
    lineas = [linea.strip() for linea in lineas]
    cabecera = {}
    posicion = 0
    while posicion < len(lineas) and not lineas[posicion].startswith("NODE_COORD_SECTION"):
        linea = lineas[posicion].strip()
        if linea:
            clave, valor = linea.split(":", 1)
            if clave.strip() in cabecera:
                raise ValueError('Campo duplicado: ' + clave.strip())
            cabecera[clave.strip()] = valor.strip()
        posicion += 1
    n = int(cabecera["DIMENSION"])
    m = int(cabecera["NUMBER OF ITEMS"])
    if not 2 <= n <= 2147483647 or not 0 <= m <= 2147483647:
        raise ValueError('Cantidad de ciudades o items fuera de rango')
    capacidad = int(cabecera['CAPACITY OF KNAPSACK'])
    vmin, vmax, renta = (float(cabecera[k]) for k in ('MIN SPEED', 'MAX SPEED', 'RENTING RATIO'))
    if not 0 < capacidad <= 9223372036854775807 or not 0 < vmin <= vmax or renta < 0 or not all(
            math.isfinite(x) for x in (vmin, vmax, renta)):
        raise ValueError('Parametros TTP invalidos')
    if posicion == len(lineas) or len(lineas) < posicion + n + 2:
        raise ValueError('Faltan ciudades o ITEMS SECTION')
    if cabecera["EDGE_WEIGHT_TYPE"] != "CEIL_2D":
        raise ValueError("Solo se admite CEIL_2D")
    ciudades = {}
    posicion += 1
    for _ in range(n):
        id_ciudad, x, y = lineas[posicion].split()
        id_ciudad = int(id_ciudad)
        if id_ciudad in ciudades:
            raise ValueError("Ciudad duplicada")
        if any(re.fullmatch(r'[+-]?[0-9]+', v) is None for v in (x,y)):
            raise ValueError('Esta implementacion requiere coordenadas escritas como enteros')
        ciudades[id_ciudad] = (int(x), int(y))
        if any(abs(v) > 10**12 for v in ciudades[id_ciudad]):
            raise ValueError('Coordenada invalida')
        posicion += 1
    while posicion < len(lineas) and not lineas[posicion]:
        posicion += 1
    if posicion == len(lineas) or not lineas[posicion].startswith("ITEMS SECTION"):
        raise ValueError("Falta ITEMS SECTION")
    posicion += 1
    if len(lineas) < posicion + m:
        raise ValueError('Faltan items')
    items = {}
    for _ in range(m):
        id_item, ganancia, peso, ciudad = map(int, lineas[posicion].split())
        if id_item in items or peso <= 0 or ganancia < 0 or ciudad not in ciudades or ciudad == 1:
            raise ValueError("Item invalido")
        items[id_item] = (ganancia, peso, ciudad)
        posicion += 1
    if any(linea and linea != 'EOF' for linea in lineas[posicion:]):
        raise ValueError('Datos sobrantes')
    if sum(p for p, _, _ in items.values()) > 9223372036854775807 or any(
            w > 9223372036854775807 for _, w, _ in items.values()):
        raise ValueError('Items fuera del rango de long long')
    if set(ciudades) != set(range(1, n + 1)) or set(items) != set(range(1, m + 1)):
        raise ValueError("IDs incompletos")
    return cabecera, ciudades, items


def leer_solucion(ruta_solucion, n):
    texto = Path(ruta_solucion).read_text(encoding="utf-8-sig")
    if texto.lstrip().startswith("["):
        lineas = texto.splitlines()
        if len(lineas) != 2:
            raise ValueError("GECCO requiere exactamente dos lineas")
        tour, elegidos = [json.loads(linea) for linea in lineas]
        if any(type(lista) is not list or any(type(x) is not int for x in lista)
               for lista in (tour, elegidos)):
            raise ValueError("GECCO requiere listas de IDs enteros")
        return tour, elegidos
    palabras = texto.split()
    if len(palabras) < n + 4:
        raise ValueError("Solucion incompleta")
    if palabras[:2] != ["TOUR", str(n)]:
        raise ValueError("Cabecera de tour invalida")
    tour = list(map(int, palabras[2:2 + n]))
    if palabras[2 + n] != "ITEMS":
        raise ValueError("Falta ITEMS")
    cantidad = int(palabras[3 + n])
    elegidos = list(map(int, palabras[4 + n:]))
    if len(elegidos) != cantidad:
        raise ValueError("Cantidad de items incorrecta")
    return tour, elegidos


def evaluar(ruta_instancia, ruta_solucion):
    cabecera, ciudades, items = leer_instancia(ruta_instancia)
    n = len(ciudades)
    tour, elegidos = leer_solucion(ruta_solucion, n)
    return evaluar_decisiones(cabecera, ciudades, items, tour, elegidos)


def evaluar_decisiones(cabecera, ciudades, items, tour, elegidos):
    n = len(ciudades)
    if not tour or tour[0] != 1 or sorted(tour) != list(range(1, n + 1)):
        raise ValueError("Tour invalido")
    if len(set(elegidos)) != len(elegidos) or not set(elegidos) <= items.keys():
        raise ValueError("IDs de items invalidos o repetidos")
    carga_ciudad = {ciudad: 0 for ciudad in ciudades}
    ganancia = 0
    for id_item in elegidos:
        beneficio, peso, ciudad = items[id_item]
        ganancia += beneficio
        carga_ciudad[ciudad] += peso
    capacidad = int(cabecera["CAPACITY OF KNAPSACK"])
    peso_total = sum(carga_ciudad.values())
    if peso_total > capacidad:
        raise ValueError("Mochila sobrecargada")
    vmax = float(cabecera["MAX SPEED"])
    vmin = float(cabecera["MIN SPEED"])
    renta = float(cabecera["RENTING RATIO"])
    if capacidad <= 0 or not 0 < vmin <= vmax or renta < 0 or not all(
            math.isfinite(x) for x in (vmin, vmax, renta)):
        raise ValueError("Parametros TTP invalidos")
    carga = 0
    tiempo = 0.0
    distancia = 0.0
    for posicion, ciudad in enumerate(tour):
        carga += carga_ciudad[ciudad]
        siguiente = tour[(posicion + 1) % n]
        x, y = ciudades[ciudad]
        sx, sy = ciudades[siguiente]
        cuadrado = (x-sx)**2 + (y-sy)**2
        raiz = math.isqrt(cuadrado)
        tramo = raiz + (raiz*raiz != cuadrado)
        velocidad = vmax - (vmax - vmin) * (carga / capacidad)
        if carga > capacidad // 2 or (vmax-vmin)/capacidad < float.fromhex('0x1.0p-1022'):
            velocidad = vmin + ((capacidad-carga)/capacidad)*(vmax-vmin)
        if carga == 0: velocidad = vmax
        if carga == capacidad: velocidad = vmin
        if not math.isfinite(velocidad) or velocidad <= 0:
            raise ValueError('Velocidad no representable')
        tiempo += tramo / velocidad
        distancia += tramo
    neta = ganancia - renta * tiempo
    if not math.isfinite(tiempo) or not math.isfinite(neta):
        raise ValueError('Tiempo u objetivo fuera del rango numerico soportado')
    return {"ganancia_final": neta,
            "ganancia_objetos": ganancia, "peso": peso_total, "distancia": distancia,
            "tiempo_viaje": tiempo}


def comprobar_preparacion_tramos(resumen):
    campos = ("preparaciones_tramos", "preparaciones_tramos_interrumpidas",
              "segundos_preparacion_tramos")
    presentes = [campo in resumen for campo in campos]
    if resumen.get("version") != "fija_v15_tramos_exactos" and not version_con_reubicacion(resumen) and not any(presentes):
        return
    if not all(presentes):
        raise ValueError("Falta el desglose de preparacion de tramos")
    completas, interrumpidas = (resumen[campo] for campo in campos[:2])
    iteraciones = resumen.get("iteraciones")
    if any(type(valor) is not int or valor < 0 for valor in (completas, interrumpidas, iteraciones)):
        raise ValueError("Contador de preparacion de tramos incorrecto")
    if interrumpidas > 1 or completas + interrumpidas > iteraciones + 1:
        raise ValueError("Preparaciones de tramos incompatibles con las iteraciones")
    if interrumpidas and (resumen.get("motivo_fin") != "tiempo" or
                         resumen.get("parametros", {}).get("segundos") == 0):
        raise ValueError("Preparacion interrumpida sin termino por tiempo")
    preparacion = resumen[campos[2]]
    evaluacion = resumen.get("segundos_evaluacion")
    if any(type(valor) not in (int, float) or not math.isfinite(valor) or valor < 0
           for valor in (preparacion, evaluacion)):
        raise ValueError("Tiempo de preparacion o evaluacion incorrecto")
    if preparacion > evaluacion + 1e-9:
        raise ValueError("La preparacion no esta incluida en el tiempo de evaluacion")
    if completas + interrumpidas == 0 and preparacion != 0:
        raise ValueError("Tiempo de preparacion sin ninguna preparacion")


def validar(ruta_instancia, prefijo):
    prefijo = str(prefijo)
    resumen = json.loads(Path(prefijo + ".resumen.json").read_text())
    comprobar_preparacion_tramos(resumen)
    comprobar_parametros_reubicacion(resumen)
    comprobar_contadores_memorias(resumen)
    modo_desempate(resumen)
    orientacion_inicial(resumen)
    cabecera, ciudades, items = leer_instancia(ruta_instancia)
    for clave, esperado in [('ciudades', len(ciudades)), ('items', len(items)),
                            ('capacidad', int(cabecera['CAPACITY OF KNAPSACK']))]:
        if type(resumen[clave]) is not int or resumen[clave] != esperado:
            raise ValueError('Metadato incorrecto: ' + clave)
    final = evaluar(ruta_instancia, prefijo + ".solucion.txt")
    inicial = evaluar(ruta_instancia, prefijo + ".inicial.txt")
    if "archivo_gecco" in resumen:
        ruta_gecco = Path(prefijo + ".gecco") / resumen["archivo_gecco"]
        if leer_solucion(ruta_gecco, resumen["ciudades"]) != leer_solucion(
                prefijo + ".solucion.txt", resumen["ciudades"]):
            raise ValueError("La salida GECCO no contiene la misma solucion")
        if evaluar(ruta_instancia, ruta_gecco) != final:
            raise ValueError("La evaluacion GECCO difiere de la interna")
    for clave, valor in final.items():
        # Pesos y beneficios son enteros: una tolerancia nunca debe ocultar un objeto incorrecto.
        discreto = clave in ('peso', 'ganancia_objetos', 'distancia')
        coincide = (valor == resumen[clave]) if discreto else math.isclose(
            valor, resumen[clave], abs_tol=1e-6, rel_tol=0)
        if not math.isfinite(valor) or not coincide:
            raise ValueError(f"Diferencia en {clave}: Python={valor}, C++={resumen[clave]}")
    if not math.isclose(inicial["ganancia_final"], resumen["ganancia_inicial"], abs_tol=1e-6, rel_tol=0):
        raise ValueError("La solucion inicial guardada no coincide con su evaluacion")
    if final["ganancia_final"] + 1e-6 < inicial["ganancia_final"]:
        raise ValueError("Se perdio la mejor solucion inicial")
    if resumen.get('version') == 'base_v4_trazable' or resumen.get('esquema_version') == 2:
        from trayectoria import comprobar_trayectoria, contrastar_evaluacion
        renta = float(cabecera['RENTING RATIO'])
        for clave, evaluacion in (('evaluacion_inicial', inicial), ('evaluacion_mejor', final)):
            if clave in resumen:
                contrastar_evaluacion(resumen[clave], evaluacion, renta, clave,
                                     ('peso', 'ganancia_objetos', 'distancia', 'tiempo_viaje', 'alquiler', 'ganancia_neta'))
        for clave, evaluacion in (('alquiler_inicial', inicial), ('alquiler_final', final)):
            if clave in resumen:
                valor = resumen[clave]
                if not math.isfinite(valor) or not math.isclose(valor, renta * evaluacion['tiempo_viaje'], abs_tol=1e-6, rel_tol=0):
                    raise ValueError('Alquiler incorrecto: ' + clave)
        if 'tarifa_alquiler' in resumen and resumen['tarifa_alquiler'] != renta:
            raise ValueError('Tarifa de alquiler incorrecta')
        comprobar_trayectoria(ruta_instancia, prefijo)
    return final


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("instancia", type=Path)
    parser.add_argument("prefijo", type=Path)
    argumentos = parser.parse_args()
    print(json.dumps(validar(argumentos.instancia, argumentos.prefijo), indent=2))
