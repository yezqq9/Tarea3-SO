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

// pasa el texto a numero, solo sirve si es un entero mayor que 0
static bool leer_positivo(const char* texto,int& valor){
    try{
        valor=stoi(texto);
    }catch(...){
        return false;
    }
    return valor>0;
}

// numero al azar entre a y b
static int rand_entre(int a,int b){
    return a+rand()%(b-a+1);
}

int main(int argc,char** argv){
    // se usa asi: ./simulador disco_MB bloque_KB mecanismo min_KB max_KB
    if(argc!=6){
        cerr<<"uso: "<<argv[0]<<" disco_MB bloque_KB mecanismo min_KB max_KB"<<endl;
        cerr<<"mecanismo: contigua, enlazada o indexada"<<endl;
        return 1;
    }

    // reviso los parametros
    int disco_mb=0;
    int bloque_kb=0;
    int min_kb=0;
    int max_kb=0;
    if(!leer_positivo(argv[1],disco_mb) || !leer_positivo(argv[2],bloque_kb) ||
       !leer_positivo(argv[4],min_kb) || !leer_positivo(argv[5],max_kb)){
        cerr<<"los tamanos deben ser enteros positivos"<<endl;
        return 1;
    }

    Disco d;
    string nombre=argv[3];
    if(nombre=="contigua") d.mec=Mecanismo::Contigua;
    else if(nombre=="enlazada") d.mec=Mecanismo::Enlazada;
    else if(nombre=="indexada") d.mec=Mecanismo::Indexada;
    else{
        cerr<<"mecanismo invalido, usar contigua, enlazada o indexada"<<endl;
        return 1;
    }
    if(min_kb>max_kb){
        cerr<<"el tamano minimo no puede ser mayor al maximo"<<endl;
        return 1;
    }
    if((disco_mb*1024)%bloque_kb!=0){
        cerr<<"el disco debe ser multiplo del tamano de bloque"<<endl;
        return 1;
    }

    // divido el disco en bloques y los dejo todos libres
    d.bloque_bytes=bloque_kb*1024;
    d.total=disco_mb*1024/bloque_kb;
    d.bloques.assign(d.total,-1);
    d.libres=d.total;
    srand(time(nullptr));

    cout<<"disco de "<<disco_mb<<" MB con "<<d.total<<" bloques de "<<bloque_kb<<" KB, asignacion "<<nombre<<endl;
    cout<<"archivos entre "<<min_kb<<" y "<<max_kb<<" KB"<<endl;
    mostrar_estado(d);

    vector<Archivo> vivos;   // archivos que existen ahora
    int creados=0;
    int eliminados=0;
    int siguiente_id=1;
    long suma_accesos=0;
    int cantidad_accesos=0;
    string motivo;
    bool seguir=true;
    int t=0;                 // segundos desde que partio

    while(seguir){
        sleep(1);
        t++;

        // cada 2 segundos se crea un archivo
        if(t%2==0){
            Archivo a;
            a.id=siguiente_id;
            a.tam_bytes=(long)rand_entre(min_kb,max_kb)*1024;
            if(asignar(d,a,motivo)){
                siguiente_id++;
                creados++;
                vivos.push_back(a);
                cout<<"[t="<<t<<"s] crea archivo "<<a.id<<" ("<<a.tam_bytes/1024<<" KB): "<<mostrar_bloques(d,a)<<endl;
                mostrar_estado(d);
            }else{
                // si no se pudo asignar se termina la simulacion
                cout<<"[t="<<t<<"s] no se pudo crear el archivo de "<<a.tam_bytes/1024<<" KB: "<<motivo<<endl;
                seguir=false;
                continue;
            }
        }

        // desde los 30 segundos, cada 5 se elimina un archivo y se accede a otro
        if(t>=30 && t%5==0){
            // elimino un archivo al azar
            if(!vivos.empty()){
                int pos=rand()%vivos.size();
                liberar(d,vivos[pos]);
                cout<<"[t="<<t<<"s] elimina archivo "<<vivos[pos].id<<endl;
                vivos.erase(vivos.begin()+pos);
                eliminados++;
                mostrar_estado(d);
            }
            // accedo a una posicion al azar de otro archivo
            if(!vivos.empty()){
                const Archivo& a=vivos[rand()%vivos.size()];
                long posicion=rand()%a.tam_bytes;
                int logico=0;
                int fisico=0;
                int accesos=0;
                buscar_bloque(d,a,posicion,logico,fisico,accesos);
                suma_accesos+=accesos;
                cantidad_accesos++;
                cout<<"[t="<<t<<"s] acceso al archivo "<<a.id<<", posicion "<<posicion<<" (bloque logico "<<logico<<"): bloque fisico "<<fisico<<", "<<accesos<<" accesos"<<endl;
                printf("   fragmentacion externa: %.1f%%\n",fragmentacion(d));
            }
        }
    }

    // estadisticas finales
    cout<<endl<<"---- estadisticas finales ----"<<endl;
    cout<<"tiempo simulado: "<<t<<" s"<<endl;
    printf("utilizacion del disco: %.1f%% (%d de %d bloques)\n",100.0*(d.total-d.libres)/d.total,d.total-d.libres,d.total);
    cout<<"archivos creados: "<<creados<<endl;
    cout<<"archivos eliminados: "<<eliminados<<endl;
    cout<<"archivos que quedan: "<<vivos.size()<<endl;
    printf("fragmentacion externa: %.1f%%\n",fragmentacion(d));
    if(cantidad_accesos>0){
        printf("promedio de accesos por busqueda: %.2f (%d busquedas)\n",(double)suma_accesos/cantidad_accesos,cantidad_accesos);
    }else{
        cout<<"promedio de accesos por busqueda: no hubo busquedas"<<endl;
    }
    return 0;
}
