# Simulador de asignacion de archivos en disco

Tarea 3 de Sistemas Operativos, Universidad Diego Portales.

Integrantes: Guliano Gianluca Bardi Arce y Bastian [Apellido].

## Que hace

Simula un disco dividido en bloques donde se van creando y eliminando archivos, usando uno de tres mecanismos de asignacion: contigua, enlazada o indexada. Los archivos no se crean fisicamente, solo se lleva el registro de que bloques usa cada uno. El programa termina solo cuando ya no se puede guardar un archivo nuevo y al final muestra estadisticas.

## Como compilar

El programa esta en C++17 y se compila con:

    make

que ejecuta g++ con las banderas `-Wall -Wextra -std=c++17` y `-lpthread` al final, sin warnings. El ejecutable se llama `simulador`. Para borrarlo se usa `make clean`. El programa no usa hilos; la bandera `-lpthread` se incluye por requisito del enunciado.

## Como ejecutar

    ./simulador disco_MB bloque_KB mecanismo min_KB max_KB [semilla]

- `disco_MB`: tamano del disco en MB.
- `bloque_KB`: tamano de cada bloque en KB.
- `mecanismo`: `contigua`, `enlazada` o `indexada`.
- `min_KB` y `max_KB`: rango de tamanos de los archivos generados, en KB.
- `semilla` (opcional): entero positivo para reproducir exactamente una ejecucion.

Todos los tamanos deben ser enteros positivos, el minimo no puede ser mayor al maximo y el disco debe ser multiplo del tamano de bloque. Si los parametros son invalidos, el programa muestra un mensaje de error y termina. Ejemplo:

    ./simulador 4 16 contigua 16 100

Nota: si se configura un disco muy pequeno, puede llenarse antes de los 30 segundos y terminar antes de que comiencen las eliminaciones y los accesos.

## Como funciona

El disco se representa como un arreglo donde cada celda vale `-1` si el bloque esta libre, o el `id` del archivo dueno si esta ocupado. Cada archivo almacena la lista de bloques que ocupa.

El simulador avanza en ciclos de 1 segundo:
- Cada 2 segundos crea un archivo con tamano aleatorio dentro del rango indicado.
- A partir de los 30 segundos, cada 5 segundos elimina un archivo al azar (liberando sus bloques) y simula el acceso a una posicion aleatoria de otro archivo activo, mostrando el bloque logico, el bloque fisico y la cantidad de accesos a disco requeridos.
- Tras cada evento se muestran los bloques ocupados y el porcentaje de fragmentacion externa.

La simulacion finaliza cuando no es posible asignar un nuevo archivo, mostrando el motivo y las estadisticas finales: tiempo simulado, utilizacion del disco, archivos creados, eliminados y restantes, fragmentacion externa y promedio de accesos por busqueda.

## Decisiones de diseno

- **Tamano de puntero:** Se asume que cada puntero ocupa 4 bytes.
- **Asignacion contigua:** Implementa primer ajuste (*First Fit*), ubicando el archivo en el primer hueco contiguo suficiente. El acceso directo se calcula desde el bloque inicial, por lo que toma `1` acceso a disco.
- **Asignacion enlazada:** Cada bloque reserva 4 bytes para el puntero al siguiente bloque, reduciendo el espacio util de datos por bloque (`bloque_bytes - 4`). Los bloques pueden dispersarse en cualquier posicion libre. Para acceder al bloque logico `i` se recorre la cadena desde el inicio, tomando `i + 1` accesos.
- **Asignacion indexada:** Cada archivo utiliza uno o mas bloques indice. Cada bloque indice almacena punteros a bloques de datos y reserva el ultimo puntero para enlazar al siguiente bloque indice en caso de archivos grandes. El acceso requiere leer los bloques indice necesarios mas `1` acceso al bloque de datos.
- **Fragmentacion externa:** Se calcula como `1 - (mayor_hueco_libre_contiguo / total_bloques_libres)`, expresado en porcentaje. Aunque se reporta en los tres modos para comparar la dispersion del espacio libre, solo impacta la asignacion contigua, ya que enlazada e indexada no requieren bloques contiguos.

## Estructura del repositorio

- `src/simulador.cpp`: codigo fuente completo del simulador.
- `Makefile`: reglas de compilacion y limpieza.
- `README.md`: documentacion del proyecto.
