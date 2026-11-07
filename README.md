# Progetto ASD 2026: Algoritmi per Grafi di Autonomous Systems

## Breve descrizione del progetto

Il progetto mira all'analisi e alla manipolazione della topologia di rete per la trasmissione dei dati su internet a livello di *Autonomous Systems* (**AS**). Il software consiste nella lettura di dataset di packet routing, nella loro conversione in grafi AS e nell'assegnazione ad ogni arco di un peso che si basa sulla frequenza con cui essi compaiono nei cammini analizzati. L'obiettivo finale è quello di stabilire, dati due nodi, il cammino ottimale (secondo il criterio *minimax*) che li collega e contare il numero di cammini ottimi presenti nel grafo, corredando poi il tutto con l'analisi sperimentale dei dati.

# Moduli principali del software

## 1. Modulo lettura ed interpretazione dei dati (DataLoader)

Legge i file .bz2, effettua il parsing, restituisce i cammini ASN.

## 2. Modulo di gestione del grafo (ASGraph)

Costruisce il grafo pesato a partire dai cammini, calcola i dati riguardanti la struttura del grafo.

## 3. Modulo di risoluzione (Solver)

Calcola il cammino minimax tra i nodi dati e il numero di cammini ottimali.

## 4. Modulo di analisi (General)

Si occupa di coordinare i moduli, raccogliere dati e tempistiche e di fornire all'utente l'interfaccia finale.