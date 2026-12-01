# Búsqueda tabú con aprendizaje para el Travelling Thief Problem

Código de los tres algoritmos evaluados en el banco final de la tesis de José Berríos Piña.

| Algoritmo | Ejecutable | Opción de ejecución |
| --- | --- | --- |
| D20-B8 | `build/b8` | `b8` |
| Avance Residual | `build/aprendices` | `residual` |
| Inversión | `build/aprendices` | `inversion` |

`mi_codigo_a_mano/cpp/` contiene la lectura y evaluación del TTP, los operadores de búsqueda y las estructuras compartidas. Los puntos de entrada están en `mi_codigo_a_mano/experimentos/explora_rl8/credito.cpp` y `mi_codigo_a_mano/experimentos/nocturna_rl_b8/credito.cpp`. La configuración auxiliar evaluada está en `datos/D20.txt`. Se conserva la estructura de directorios de las fuentes para resolver sus dependencias.

## Compilar

Requiere Python 3.11 o posterior, GCC con soporte de C++17 y el enlazador GNU. Desde la raíz del repositorio:

```sh
python3 herramientas/compilar.py
```

La compilación produce dos ejecutables. `build/compilacion.json` registra las opciones empleadas y la huella de las fuentes y los binarios.

## Ejecutar un algoritmo

El programa parte de una instancia `.ttp` y de una solución inicial factible en el formato de la tesis (`TOUR` e `ITEMS`). [El listado de entradas](evidencia/entradas.csv) identifica los archivos `.ttp` que debes obtener del conjunto de referencia y permite verificar sus huellas SHA-256. Las nueve iniciales guardadas están en [datos/inicial/](datos/inicial/). `resultados/ejemplo` será un directorio nuevo para las salidas.

```sh
python3 herramientas/ejecutar.py inversion \
  ruta/a280_n279_bounded-strongly-corr_01.ttp datos/inicial/a280-BSC01.inicial.txt resultados/ejemplo \
  --semilla-maestra 50000001 --segundos 596
```

Usa `b8`, `residual` o `inversion` como primer argumento. Al terminar, la herramienta contrasta la ganancia neta inicial y la mejor solución con el evaluador Python. El programa guarda la mejor solución en `mejor.txt`, su resumen en `resultado.json` y los récords intermedios en `mejoras.csv`.

## Protocolo de la tesis

El banco final se ejecutó en Ubuntu 22.04.5 LTS con GCC 11.4.0 y seis procesos simultáneos. Se usaron nueve instancias, las semillas maestras `50000001` a `50000010` y una solución inicial compartida por instancia. Cada corrida tuvo 596 segundos nominales de búsqueda y un tope de 600 segundos para el proceso. El límite temporal puede dar lugar a un número diferente de iteraciones en otro equipo.

| Evidencia | Contenido |
| --- | --- |
| [entradas.csv](evidencia/entradas.csv) | Nombres y huellas de las entradas, semilla de CLK y tiempos de construcción medidos. |
| [corridas.csv](evidencia/corridas.csv) | Las 270 corridas con semillas, objetivos, brechas, tiempos y actividad de los agentes. |
| [resumen_instancias.csv](evidencia/resumen_instancias.csv) | Estadísticos por instancia y algoritmo, con semillas de los extremos. |
| [pareadas.csv](evidencia/pareadas.csv) | Diferencias entre algoritmos para las mismas instancias y semillas. |
| [comparacion_literatura.csv](evidencia/comparacion_literatura.csv) | Medias de la evaluación y de las referencias bibliográficas seleccionadas. |
| [validacion.json](evidencia/validacion.json) | Recuento de las comprobaciones, huellas de salidas y dos decisiones de Inversión. |

El [registro de desarrollo](exploracion/README.md) reúne los principales ensayos previos y enlaza a fragmentos de su implementación.

## Contraste con valoraciones congeladas

Se ejecutaron 180 corridas adicionales para comparar cada agente con su propia variante de tabla inicial congelada. Cada corrida recibió la misma instancia, inicial, semilla y presupuesto de su comparador adaptativo. Consulta el [protocolo, los datos y el comando de reproducción](evidencia/atribucion/README.md).

## Figuras complementarias

| Figura | Datos |
| --- | --- |
| [Tiempo del último récord](figuras/anexos/tiempo_ultimo_record.pdf) | Una observación por semilla y mediana de cada grupo en [corridas.csv](evidencia/corridas.csv). |
| [Componentes de la mejora](figuras/anexos/componentes_mejora.pdf) | [componentes_mejora.csv](evidencia/componentes_mejora.csv) registra la ganancia de los objetos y el costo de viaje de la inicial y del resultado final. Los cambios se dividen por la referencia bibliográfica de la instancia y se multiplican por 100. |
| [Alcance de las intervenciones](figuras/anexos/alcance_intervenciones.pdf) | Número de semillas con al menos un desvío aplicado y número con al menos un desvío asociado a una acción distinta de la inicial, a partir de [corridas.csv](evidencia/corridas.csv). |
| [Tiempo hasta el escape en fnl4461 U01](figuras/anexos/escapes_fnl4461_u01.pdf) | [escapes_fnl4461_u01.csv](evidencia/atribucion/escapes_fnl4461_u01.csv) registra el primer cruce por semilla en Inversión adaptativa y congelada. El umbral es el mejor resultado de D20-B8 más 1.000 unidades de ganancia neta. |
| [Primer cruce en fnl4461 USW01](figuras/anexos/cruces_fnl4461_usw01.pdf) y [primer cruce en pla33810 BSC01](figuras/anexos/cruces_pla33810_bsc01.pdf) | [cruces_referencia_b8.csv](evidencia/atribucion/cruces_referencia_b8.csv) registra cuándo cada semilla alcanzó la mediana del $Z$ final de D20-B8 en su instancia. Una celda vacía indica que no alcanzó el umbral en 596 s. |
| [Ventaja de actualizar las valoraciones](figuras/anexos/aprendizaje_frente_a_congelado.pdf) | [pareadas_atribucion.csv](evidencia/atribucion/pareadas_atribucion.csv) contiene las 180 diferencias pareadas. Los valores positivos favorecen actualizar las valoraciones. |
