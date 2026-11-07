# Progetto ASD 2026: Algoritmi per Grafi di Autonomous Systems

## Breve descrizione del progetto

Il progetto mira all'analisi e alla manipolazione della topologia di rete per la trasmissione dei dati su internet a livello di *Autonomous Systems* (**AS**). Il software consiste nella lettura di dataset di packet routing, nella loro conversione in grafi AS e nell'assegnazione ad ogni arco di un peso che si basa sulla frequenza con cui essi compaiono nei cammini analizzati. L'obiettivo finale è quello di stabilire, dati due nodi, il cammino ottimale (secondo il criterio *minimax*) che li collega e contare il numero di cammini ottimi presenti nel grafo, corredando poi il tutto con l'analisi sperimentale dei dati.

# Moduli principali del software

## 1. Modulo lettura ed interpretazione dei dati (DataLoader)

Legge i file .bz2, effettua il parsing, restituisce i cammini ASN.

### 1.1 Input:
Il modulo deve ricevere in input file `.bz2` contenenti dataset dei path di AS.

### 1.2 Output:
Il modulo deve restituire in output vettori dinamici contenenti i cammini AS presenti nel file in input.

## 2. Modulo di gestione del grafo (ASGraph)

Costruisce il grafo pesato a partire dai cammini, calcola i dati riguardanti la struttura del grafo.

### 2.1 Input:
Il modulo deve ricevere in input vettori dinamici di ASN forniti da **DataLoader**.

### 2.2 Output:
Il modulo dovrà restituire in output un Grafo, con interfaccia interrogabile dagli altri moduli e che contiente tutte le informazioni definite di seguito.

## 3. Modulo di risoluzione (Solver)

Calcola il cammino minimax tra i nodi dati e il numero di cammini ottimali.

### 3.1 Input:
Il modulo deve ricevere in input il codice di due AS dei quali si vuole calcolare peso e numero dei cammini *minimax*.

### 3.2 Output:
Il modulo dovrà restituire in output: 
* Il peso del cammino *minimax* ottimale.
* Numero dei cammini *minimax* ottimali.
* La sequenza effettiva dei nodi di uno dei cammini ottimali.

## 4. Modulo di analisi (General)

Si occupa di coordinare i moduli, raccogliere dati e tempistiche e di fornire all'utente l'interfaccia finale.

### 4.2 Input:
Il modulo deve ricevere in input:
* uno o potenzialmente più file `.bz2` dei path AS.
* una o potenzialmente più coppie di ASN dei nodi su cui svolgere l'analisi.

### 4.3 Output:
Il modulo dovrà restituire in output un'interfaccia interrogabile dall'utente (definita in seguito).