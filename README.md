# Simulador de asignacion de archivos en disco

Tarea 3 de Sistemas Operativos, Universidad Diego Portales.

Integrantes: Guliano Gianluca Bardi Arce y Bastián Ampuero.

## Qué hace

Simula un disco dividido en bloques donde se van creando y eliminando archivos, usando uno de tres mecanismos de asignacion: contigua, enlazada o indexada. Los archivos no se crean fisicamente, solo se lleva el registro de que bloques usa cada uno. El programa termina solo cuando ya no se puede guardar un archivo nuevo y al final muestra estadisticas.

## Cómo compilar

El programa esta en C++17 y se compila con:

    make

que ejecuta g++ con las banderas -Wall -Wextra -std=c++17 y -lpthread al final, sin warnings. El ejecutable se llama simulador. Para borrarlo se usa make clean. El programa no usa hilos, la bandera -lpthread se deja porque la tarea la pide.

## Como ejecutar

    ./simulador disco_MB bloque_KB mecanismo min_KB max_KB

disco_MB es el tamano del disco en MB y bloque_KB el tamano de cada bloque en KB. El mecanismo puede ser contigua, enlazada o indexada. min_KB y max_KB son el rango de tamanos de los archivos que se generan, en KB. Todos los tamanos deben ser enteros positivos, el minimo no puede ser mayor al maximo y el disco tiene que ser multiplo del tamano del bloque. Si algo esta mal el programa muestra un mensaje y termina. Un ejemplo:

    ./simulador 4 16 contigua 16 100

Ojo con los discos muy chicos: si se llenan antes de los 30 segundos, la simulacion termina antes de que empiecen las eliminaciones y los accesos.

## Como funciona

El disco es un arreglo con un valor por bloque: -1 si el bloque esta libre y, si esta ocupado, el numero del archivo dueno. Cada archivo guarda la lista de bloques que usa, asi siempre se sabe donde esta.

El programa avanza de a un segundo. Cada 2 segundos crea un archivo con un tamano al azar dentro del rango. A partir de los 30 segundos, cada 5 segundos hace dos cosas: elimina un archivo al azar, liberando sus bloques, y simula el acceso a una posicion al azar de otro archivo, mostrando el bloque logico, el bloque fisico y la cantidad de accesos a disco que hicieron falta. Despues de cada evento se muestra cuantos bloques hay ocupados y la fragmentacion externa.

La simulacion termina cuando no se puede crear un archivo, ya sea porque no quedan bloques libres suficientes o, en la contigua, porque hay espacio pero no hay un hueco de bloques seguidos donde quepa. En ese caso se muestra el motivo y las estadisticas finales: utilizacion del disco, archivos creados, eliminados y que quedan, fragmentacion externa y promedio de accesos por busqueda.

## Decisiones de diseño

Supusimos que cada puntero ocupa 4 bytes.

En la asignacion contigua se usa el primer ajuste: el archivo va en el primer hueco donde quepan todos sus bloques. Para buscar una posicion se calcula directo desde el bloque inicial, asi que cuenta 1 acceso.

En la asignacion enlazada cada bloque guarda un puntero al siguiente, entonces en cada bloque caben 4 bytes menos de datos y un archivo necesita mas bloques que en los otros mecanismos. Los bloques pueden estar en cualquier lugar libre del disco. Para llegar al bloque numero i hay que recorrer la cadena desde el primero, asi que cuenta i + 1 accesos.

En la asignacion indexada cada archivo tiene uno o mas bloques indice. Un bloque indice guarda punteros a los bloques de datos y el ultimo puntero apunta al siguiente bloque indice, para que los archivos grandes tambien quepan. Para buscar una posicion se leen los bloques indice hasta llegar al que tiene el puntero y despues el bloque de datos. Con un solo bloque indice son 2 accesos.

La fragmentacion externa se calcula como 1 menos el hueco libre mas grande dividido por el total de bloques libres, en porcentaje. Vale 0 si todo el espacio libre esta junto y sube mientras mas cortado esta. Se calcula igual en los tres mecanismos, pero solo la contigua se ve afectada de verdad, porque es la unica que necesita bloques seguidos.

El promedio de accesos se saca de todas las busquedas que se hicieron durante la simulacion.

## Estructura del repositorio

- src/simulador.cpp: todo el programa. Tiene las funciones para asignar y liberar bloques, buscar un bloque de un archivo, calcular la fragmentacion y el main con el ciclo de eventos.
- Makefile: compilacion.
- README.md: este archivo.
