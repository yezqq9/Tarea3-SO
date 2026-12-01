# Simulador de asignación de archivos en disco

Tarea 3 de Sistemas Operativos, Universidad Diego Portales.

Integrantes: Guliano Bardi y Bastián Ampuero.

## Qué hace

Simula un disco dividido en bloques donde se van creando y eliminando archivos, usando uno de tres mecanismos de asignación: contigua, enlazada o indexada. Los archivos no se crean físicamente, solo se lleva el registro de qué bloques usa cada uno. El programa termina solo cuando ya no se puede guardar un archivo nuevo y al final muestra estadísticas.

## Cómo compilar

El programa está en C++17 y se compila con:

    make

que ejecuta g++ con las banderas -Wall -Wextra -std=c++17 y -lpthread al final, sin warnings. El ejecutable se llama simulador. Para borrarlo se usa make clean. El programa no usa hilos, la bandera -lpthread se deja porque la tarea la pide.

## Cómo ejecutar

    ./simulador disco_MB bloque_KB mecanismo min_KB max_KB

disco_MB es el tamaño del disco en MB y bloque_KB el tamaño de cada bloque en KB. El mecanismo puede ser contigua, enlazada o indexada. min_KB y max_KB son el rango de tamaños de los archivos que se generan, en KB. Todos los tamaños deben ser enteros positivos, el mínimo no puede ser mayor al máximo y el disco tiene que ser múltiplo del tamaño del bloque. Si algo está mal el programa muestra un mensaje y termina. Un ejemplo:

    ./simulador 4 16 contigua 16 100

Ojo con los discos muy chicos: si se llenan antes de los 30 segundos, la simulación termina antes de que empiecen las eliminaciones y los accesos.

## Cómo funciona

El disco es un arreglo con un valor por bloque: -1 si el bloque está libre y, si está ocupado, el número del archivo dueño. Cada archivo guarda la lista de bloques que usa, así siempre se sabe dónde está.

El programa avanza de a un segundo. Cada 2 segundos crea un archivo con un tamaño al azar dentro del rango. A partir de los 30 segundos, cada 5 segundos hace dos cosas: elimina un archivo al azar, liberando sus bloques, y simula el acceso a una posición al azar de otro archivo, mostrando el bloque lógico, el bloque físico y la cantidad de accesos a disco que hicieron falta. Después de cada evento se muestra cuántos bloques hay ocupados y la fragmentación externa.

La simulación termina cuando no se puede crear un archivo, ya sea porque no quedan bloques libres suficientes o, en la contigua, porque hay espacio pero no hay un hueco de bloques seguidos donde quepa. En ese caso se muestra el motivo y las estadísticas finales: utilización del disco, archivos creados, eliminados y que quedan, fragmentación externa y promedio de accesos por búsqueda.

## Decisiones de diseño

Supusimos que cada puntero ocupa 4 bytes.

En la asignación contigua se usa el primer ajuste: el archivo va en el primer hueco donde quepan todos sus bloques. Para buscar una posición se calcula directo desde el bloque inicial, así que cuenta 1 acceso.

En la asignación enlazada cada bloque guarda un puntero al siguiente, entonces en cada bloque caben 4 bytes menos de datos y un archivo necesita más bloques que en los otros mecanismos. Los bloques pueden estar en cualquier lugar libre del disco. Para llegar al bloque número i hay que recorrer la cadena desde el primero, así que cuenta i + 1 accesos.

En la asignación indexada cada archivo tiene uno o más bloques índice. Un bloque índice guarda punteros a los bloques de datos y el último puntero apunta al siguiente bloque índice, para que los archivos grandes también quepan. Para buscar una posición se leen los bloques índice hasta llegar al que tiene el puntero y después el bloque de datos. Con un solo bloque índice son 2 accesos.

La fragmentación externa se calcula como 1 menos el hueco libre más grande dividido por el total de bloques libres, en porcentaje. Vale 0 si todo el espacio libre está junto y sube mientras más cortado está. Se calcula igual en los tres mecanismos, pero solo la contigua se ve afectada de verdad, porque es la única que necesita bloques seguidos.

El promedio de accesos se saca de todas las búsquedas que se hicieron durante la simulación.

## Estructura del repositorio

- src/simulador.cpp: todo el programa. Tiene las funciones para asignar y liberar bloques, buscar un bloque de un archivo, calcular la fragmentación y el main con el ciclo de eventos.
- Makefile: compilación.
- README.md: este archivo.

## Video de demostración

- Enlace: https://youtu.be/AIskwHo7WMQ
