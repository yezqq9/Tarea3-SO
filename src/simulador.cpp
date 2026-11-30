#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <unistd.h>
using namespace std;

// cada puntero ocupa 4 bytes
const int TAM_PUNTERO=4;

enum class Mecanismo{Contigua,Enlazada,Indexada};

// un archivo guarda los bloques que usa para saber donde esta
struct Archivo{
    int id;
    long tam_bytes;
    vector<int> datos;    // bloques con datos, en orden
    vector<int> indices;  // bloques indice (solo en la indexada)
};

// el disco es un arreglo de bloques, -1 es libre y si no es el id del archivo
struct Disco{
    int total;
    int bloque_bytes;
    Mecanismo mec;
    vector<int> bloques;
    int libres;
};

// division redondeando hacia arriba
static int dividir_arriba(long a,long b){
    return (int)((a+b-1)/b);
}

// cuantos bloques de datos necesita un archivo
static int bloques_de_datos(const Disco& d,long tam_bytes){
    // en la enlazada cada bloque pierde 4 bytes por el puntero
    if(d.mec==Mecanismo::Enlazada){
        return dividir_arriba(tam_bytes,d.bloque_bytes-TAM_PUNTERO);
    }
    return dividir_arriba(tam_bytes,d.bloque_bytes);
}

// punteros a datos que caben en un bloque indice, el ultimo apunta al siguiente indice
static int punteros_por_indice(const Disco& d){
    return d.bloque_bytes/TAM_PUNTERO-1;
}

// el tramo mas largo de bloques libres seguidos
static int mayor_hueco(const Disco& d){
    int mejor=0;
    int actual=0;
    for(int i=0;i<d.total;i++){
        if(d.bloques[i]==-1){
            actual++;
            if(actual>mejor) mejor=actual;
        }else{
            actual=0;
        }
    }
    return mejor;
}

// fragmentacion externa en porcentaje: 0 si todo el espacio libre esta junto
static double fragmentacion(const Disco& d){
    if(d.libres==0) return 0;
    return 100.0*(1.0-(double)mayor_hueco(d)/d.libres);
}
