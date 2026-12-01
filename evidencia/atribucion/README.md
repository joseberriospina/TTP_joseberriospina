# Contraste de actualización de valoraciones

El banco principal contiene 270 corridas de D20-B8, Avance Residual e Inversión. El contraste adicional contiene 180 corridas nuevas, diez por instancia para cada agente con su tabla inicial congelada. Las dos evaluaciones se realizaron en el mismo equipo Linux, en ventanas distintas. Se usaron las mismas nueve instancias, iniciales, semillas y seis puestos. Las corridas tuvieron 596 segundos nominales de búsqueda y un tope de 600 segundos.

La opción de congelación conserva las valoraciones iniciales en cero. El agente conserva sus ofertas, condiciones de intervención, sorteos y cálculo de la recompensa. La opción añade una condición al momento de escribir la tabla. [Los cambios del solver](cambios_solver.patch) muestran la diferencia de fuentes entre el banco original y el contraste. [La procedencia](procedencia.json) identifica los binarios Linux, las huellas de las fuentes modificadas y las verificaciones por corrida.

Para ejecutar una de las variantes congeladas, compila como indica el [README principal](../../README.md) y usa el modificador `--congelar-valoraciones` desde la raíz:

```sh
python3 herramientas/ejecutar.py inversion \
  ruta/fnl4461_n44600_uncorr_01.ttp datos/inicial/fnl4461-U01.inicial.txt resultados/inversion_congelada \
  --semilla-maestra 50000001 --segundos 596 --congelar-valoraciones
```

Usa `residual` como primer argumento para Avance Residual. El lanzador de una corrida verifica la solución inicial, la mejor solución y el indicador de tabla congelada. La validación del banco registró además las verificaciones de la política, los sorteos y los testigos físicos durante el cierre en Linux.

| Archivo | Contenido |
| --- | --- |
| [corridas_congeladas.csv](corridas_congeladas.csv) | 180 corridas con ganancia neta, tiempo, iteraciones y desvíos. |
| [pareadas_atribucion.csv](pareadas_atribucion.csv) | Pareo por agente, instancia y semilla. Incluye D20-B8 como referencia. |
| [resumen_instancias.csv](resumen_instancias.csv) | Estadísticos y contrastes por instancia y agente. |
| [resumen_global.csv](resumen_global.csv) | Brechas medias, balance de parejas e intervalos descriptivos por agente. |
| [hitos_convergencia.csv](hitos_convergencia.csv) | Trayectorias a tiempos seleccionados de las 180 corridas nuevas y las 270 reutilizadas. |
| [escapes_fnl4461_u01.csv](escapes_fnl4461_u01.csv) | Primer cruce del umbral de escape para cada semilla de Inversión, con ambas políticas. |
| [cruces_referencia_b8.csv](cruces_referencia_b8.csv) | Primer cruce de la mediana final de D20-B8 en fnl4461 USW01 y pla33810 BSC01. Incluye D20-B8 y las políticas adaptativa y congelada de Inversión y Avance Residual, respectivamente. |

En las tablas, la ventaja en puntos porcentuales es la brecha de la variante congelada menos la de la adaptativa. Los valores positivos favorecen actualizar las valoraciones. Los intervalos descriptivos del 95 % se calcularon mediante 20.000 remuestreos de semillas. Para el agregado, se mantienen juntas las nueve observaciones asociadas a cada semilla y se da igual peso a cada instancia.
