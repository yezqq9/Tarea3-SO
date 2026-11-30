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

// reserva los bloques del archivo, si no se puede devuelve false y el motivo
static bool asignar(Disco& d,Archivo& a,string& motivo){
    int n=bloques_de_datos(d,a.tam_bytes);
    int extra=0;
    // en la indexada tambien hacen falta bloques indice
    if(d.mec==Mecanismo::Indexada){
        extra=dividir_arriba(n,punteros_por_indice(d));
    }

    // si no hay bloques libres suficientes no se puede en ningun mecanismo
    if(d.libres<n+extra){
        motivo="no hay espacio suficiente en el disco";
        return false;
    }

    if(d.mec==Mecanismo::Contigua){
        // busco el primer hueco donde quepan los n bloques seguidos
        int inicio=-1;
        int seguidos=0;
        for(int i=0;i<d.total && inicio==-1;i++){
            if(d.bloques[i]==-1){
                seguidos++;
                if(seguidos==n) inicio=i-n+1;
            }else{
                seguidos=0;
            }
        }
        // hay espacio en total pero no seguido
        if(inicio==-1){
            motivo="la fragmentacion externa impide encontrar "+to_string(n)+" bloques seguidos";
            return false;
        }
        for(int i=0;i<n;i++){
            a.datos.push_back(inicio+i);
        }
    }else{
        // enlazada e indexada pueden usar cualquier bloque libre
        int pedidos=n+extra;
        for(int i=0;i<d.total && pedidos>0;i++){
            if(d.bloques[i]==-1){
                // primero se reservan los bloques indice y despues los de datos
                if((int)a.indices.size()<extra) a.indices.push_back(i);
                else a.datos.push_back(i);
                pedidos--;
            }
        }
    }

    // marco los bloques como ocupados por este archivo
    for(size_t i=0;i<a.datos.size();i++){
        d.bloques[a.datos[i]]=a.id;
        d.libres--;
    }
    for(size_t i=0;i<a.indices.size();i++){
        d.bloques[a.indices[i]]=a.id;
        d.libres--;
    }
    return true;
}

// libera todos los bloques de un archivo
static void liberar(Disco& d,const Archivo& a){
    for(size_t i=0;i<a.datos.size();i++){
        d.bloques[a.datos[i]]=-1;
        d.libres++;
    }
    for(size_t i=0;i<a.indices.size();i++){
        d.bloques[a.indices[i]]=-1;
        d.libres++;
    }
}

// busca el bloque de una posicion del archivo y cuenta cuantos accesos a disco hacen falta
static void buscar_bloque(const Disco& d,const Archivo& a,long posicion,int& logico,int& fisico,int& accesos){
    if(d.mec==Mecanismo::Contigua){
        // con el bloque inicial se calcula directo
        logico=posicion/d.bloque_bytes;
        fisico=a.datos[logico];
        accesos=1;
    }else if(d.mec==Mecanismo::Enlazada){
        // hay que seguir la cadena de punteros desde el primer bloque
        logico=posicion/(d.bloque_bytes-TAM_PUNTERO);
        fisico=a.datos[logico];
        accesos=logico+1;
    }else{
        // se leen los bloques indice hasta el que tiene el puntero y despues el dato
        logico=posicion/d.bloque_bytes;
        fisico=a.datos[logico];
        accesos=logico/punteros_por_indice(d)+1+1;
    }
}

// texto con los bloques del archivo, solo los primeros 10 para que no sea tan largo
static string mostrar_bloques(const Disco& d,const Archivo& a){
    if(d.mec==Mecanismo::Contigua){
        return "bloques "+to_string(a.datos.front())+" a "+to_string(a.datos.back());
    }
    string texto="";
    if(!a.indices.empty()){
        texto+="indice en "+to_string(a.indices.front())+", ";
    }
    texto+="datos en ";
    for(size_t i=0;i<a.datos.size() && i<10;i++){
        texto+=to_string(a.datos[i])+" ";
    }
    if(a.datos.size()>10) texto+="...";
    return texto;
}

// muestra como va el disco
static void mostrar_estado(const Disco& d){
    printf("   disco: %d/%d bloques ocupados, fragmentacion externa %.1f%%\n",d.total-d.libres,d.total,fragmentacion(d));
}
