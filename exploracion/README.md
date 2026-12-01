# Ensayos de desarrollo

Registro breve de las variantes anteriores al cierre de la evaluación. Cada comparación se lee dentro de su propio conjunto de instancias, semillas y presupuesto.

## Largos de las listas tabú

- **Ajuste incremental.** Se probó aumentar, mantener o reducir el largo de cada memoria con realimentación sobre el progreso. Los diagnósticos dieron poca señal de bloqueo de ruta en comparación con la de mochila. Distintos descuentos y planes de exploración dieron resultados irregulares.
- **Pares de largos.** Se probó elegir un par directamente. En el contraste de perfiles del 8–9 de noviembre, con nueve semillas por geometría a 600 s, la brecha fue 2,5273 % en fnl4461 BSC01 y 2,4270 % en pla33810 BSC01. En el contraste compacto del 9 de noviembre, con tres semillas, fue 2,5230 % y 2,5278 %, respectivamente. Este último mejoró la cobertura del agente, pero no superó la selección aleatoria equivalente. Las listas de largo 10 se mantuvieron en los algoritmos finales.

## Perturbación y reparación

- **Coordinación continua.** El ensayo de tres semillas por geometría BSC01, el 12 de noviembre, permitió evaluar cambios conjuntos de ruta y empaque. Las brechas fueron 0,3138 % en a280, 2,5290 % en fnl4461 y 2,1586 % en pla33810. El beneficio varió con la escala y la búsqueda en la instancia grande dispuso de menos trabajo ordinario.
- **Reparación regional.** En un diagnóstico del 18 de noviembre se comparó aplicar u omitir la misma propuesta a partir de 21 estados, con trabajo controlado. La diferencia media de ganancia neta fue −84,12 en a280 BSC01, −34,46 en fnl4461 BSC01 y +2.804,04 en pla33810 BSC01. Los estados provenían de distintas capturas dentro de corridas y no constituyen 21 semillas independientes. En una revisión posterior se examinaron niveles de intervención regional y ventanas posteriores. Se conserva como muestra de esta familia el código de [delimitación](dp12_45/region.h), [reparación](dp12_45/reparacion.h) y [propuesta](dp12_45/proponer.inc) de esa línea.
- **Retiro aleatorio con bloqueo.** Se ensayaron dosis de 15/25/30 % y bloqueo temporal. En la evaluación focal del 29 de noviembre obtuvo 2,6397 % de brecha media frente a 2,6332 % de D20-B8, con cuatro semillas y cuatro instancias a 596 s de búsqueda. En a280 U01, las 791 intervenciones aplicadas en el conjunto de perfiles dejaron un solo retiro efectivo cada una y todas las corridas terminaron con el mismo valor de D20-B8.
- **Retiro guiado tardío.** En el mismo panel ganó las cuatro parejas contra D20-B8 en fnl4461 U01, donde Inversión mantuvo la mejor media del contraste. Los perfiles de retiro, bloqueo, crédito y aplicación se pueden consultar en [meseta.h](mesetas_rl/meseta.h) y [aplicar_meseta.inc](mesetas_rl/aplicar_meseta.inc).

## Selección de operadores y acciones

- **Programas auxiliares.** En fnl4461 y pla33810 BSC01, cuatro semillas de transferencia y 600 s de búsqueda, las brechas medias fueron 1,4992 % con D20, 1,4937 % con el selector aprendido y 1,1524 % con los bloques fijos. Los bloques alternan cada ocho elecciones auxiliares. Véase [programas.h](programas8h/programas.h).
- **Ruleta con respaldo.** En nueve instancias y diez semillas por instancia, con 596 s de búsqueda, las brechas medias en Windows fueron 1,985 % para D20-B8, 2,330 % para la ruleta fija al 3 % de retiro múltiple y 2,230 % para la ruleta aprendida al 3 %. Véanse [ruleta.h](lluvia_ocho_horas/ruleta.h) y su [integración](lluvia_ocho_horas/hook.inc).
- **PG10 y Doble.** En el panel Windows de nueve instancias y diez semillas, con 596 s de búsqueda, las brechas medias fueron 1,985 % para D20-B8, 2,093 % para PG10 y 2,138 % para Doble. PG10 mejoró la media de fnl4461 USW01. Doble también mejoró esa instancia y a280 USW01. Se conserva el [agente tabular con gradiente de política](b8_pg_oportunidad/aprendiz.h) y el [cálculo de admisión](b8_pg_oportunidad/liberacion.h) de la línea de PG10, así como el [selector](impulsos_rl_b8/selector.h) y la [aplicación](impulsos_rl_b8/aplicar_impulso.inc) de los desvíos de Doble y agentes relacionados.

Los fragmentos de código conservan su contenido original. Formaban parte de ejecutables de desarrollo y sus dependencias históricas pueden diferir de las actuales. La compilación del repositorio está destinada a los tres algoritmos de la [evaluación final](../README.md).
