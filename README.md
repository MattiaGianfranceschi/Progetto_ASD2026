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

### 1.3 Funzionalità richieste:
Il modulo deve:
* Decomprimere i file `.bz2` in input.
* Compiere il parsing delle stringhe di testo, individuando prima il blocco dei cammini AS e poi utilizzando la punteggiatura per isolare ciascun ASN (Autonomous System Number). Se una riga è dunque della forma: \
`routeviews/routeviews|5 1849|702|701|3479 141.165.0.0/16 i 158.43.133.48` \
sarà necessario isolare prima il blocco `1849|702|701|3479` e poi utilizzare `|` per separare ciascun ASN.
* Eliminare eventuali *self-loop*, ovvero ripetizioni consecutive dello stesso ASN.
* Inserire gli ASN in vettori dinamici che rappresenteranno l'output del modulo.

Ciascuna di queste operazioni dovrà essere svolta riga per riga per evitare problemi di memoria, dunque il flow di lavoro sarà: decompressione di una riga, parsing, inserimento in vettore dinamico, restituzione del vettore al modulo successivo, ripetere da capo.

### 1.4 Strutture dati, librerie e algoritmi necessari:
* Vettori dinamici.
* Libreria `libbz2`.
* Librerie `string` e `sstream` per il parsing.

### 1.5 Complessità attesa:
Il tempo richiesto dovrebbe essere lineare rispetto alla dimensione del file di input.

### 1.6 Casi limite:
Il modulo deve restituire errore se il file in input è vuoto, o se non è presente al suo interno alcun cammino AS.

### 1.7 Interazioni con gli altri moduli:
L'output di **DataLoader** sarà utilizzato dal modulo successivo (**ASGraph**) come input.

## Appendice 1: Dettagli di implementazione DataLoader

### (a) Tipi di dato ed eccezioni

- **ASN**: alias per un intero a 32 bit.
- **ASPath**: alias per un vettore di ASN, verrà usato per conservare i cammini letti.
- **DataLoaderError**: deriva da `std::runtime_error` e serve a segnalare file vuoto, mancante, corrotto o senza cammini.

### (b) Interfaccia pubblica

- Costruttore: `DataLoader(const std::string& filename,std::size_t pathBlock = 1,char asSeparator = '|');` dove `pathblock` è la posizione del blocco dove si trova il cammino (settato di default a 1), `asSeparator` è il carattere che separa gli ASN nel cammino.

- `nextPath(ASPath& path)` scrive in 'path' il prossimo cammino; ritorna false a fine file.

- `pathsRead`: numero di cammini restituiti finora.

- `linesSkipped`: numero di righe saltate (non valide).

### (c) Stato Interno

- `file_`: puntatore al file .bz2 da decomprimere.

- `bz_`: puntatore alla struttura di stato interna gestita dalla libreria `libbz2` per la decompressione.

- `finished_`: true quando finisce il file.

- `buffer_`: blocco di memoria temporaneo che ospita i byte decompressi volta per volta.

- `bufPos_`: indice di lettura dentro `buffer_`.

- `bufLen_`: numero di byte effettivamente validi dentro `buffer_` (`buffer_` sarà settato ad una lunghezza di 64 KB, ma non sempre sarà riempito del tutto, per esempio a fine file).

### (d) Funzioni interne

- `fillBuffer`: decomprime il blocco successivo di dati in `buffer_`. Restituisce false quando non c'è più nulla da leggere.

- `readLine`: prende in input una `string`, legge i caratteri dal `buffer_` e li passa alla stringa. Ritorna false a fine file. Ignora `\n` e `\r`. La funzionalità principale di readLine è quella di ricostruire le linee del dataset: `fillBuffer` consegna blocchi da 64 KiB che non rispettano le righe, un blocco può finire a metà riga, o addirittura tra il `\r` e il `\n`. `readLine` ricostruisce le righe intere a partire dai blocchi.

- `parseLine`: prende in input la stringa letta da `readLine` e un vettore di ASN (`ASPath`). Isola il blocco del cammino AS, lo spezza negli ASN e ne elimina le ripetizioni consecutive (1234 1234 5678 -> 1234 5678) e lo passa nel `ASPath`. Ritorna false se la riga non contiene un cammino valido.

- `nextPath`: coordina il flusso. Legge la riga con `readLine`. Fintanto che quest'ultima restituisce true, passa la stringa a `parseLine` e aumenta eventualmente i conteggi di `pathsRead_` e `linesSkipped_`. Restituisce false a fine file. Lancia DataLoaderError se il file è finito e non è stato trovato nemmeno un cammino AS valido.

- `parseASN`: converte una stringa di sole cifre in un ASN a 32 bit.

## 2. Modulo di gestione del grafo (ASGraph)

Costruisce il grafo pesato a partire dai cammini, calcola i dati riguardanti la struttura del grafo.

### 2.1 Input:
Il modulo deve ricevere in input vettori dinamici di ASN forniti da **DataLoader**.

### 2.2 Output:
Il modulo dovrà restituire in output un Grafo, con interfaccia interrogabile dagli altri moduli e che contiente tutte le informazioni definite di seguito.

### 2.3 Funzionalità richieste:
Il modulo deve:
* Mappare gli ASN in input in interi consecutivi tramite tabelle hash per evitare sprechi di memoria.
* Creare un grafo non orientato tramite liste di adiacenza, dove c'è un arco tra i nodi `ASNi` e `ASNj` se e solo se la sequenza `ASNi|ASNj` è presente nei path AS.
* Assegnare un peso ad ogni arco presente nel grafo: l'arco `ASNi - ASNj` ha peso `x`, dove `x` è la frequenza dell'apparizione della sequenza `ASNi|ASNj` o `ASNj|ASNi` nei path AS
* Aggiornare in maniera dinamica il grafo, dunque ad ogni inserimento di nodi è necessario aggiornare la frequenza degli archi interessati
* Individuare la componente connessa massimale all'interno del grafo
* Calcolare e conservare le informazioni strutturali del grafo, ovvero numero di nodi, numero di archi e il numero di archi presenti per ogni peso possibile (ovvero per ogni n intero positivo, quanti archi ASNi|ASNj ci sono con peso n).

### 2.4 Strutture dati, librerie e algoritmi necessari:
* Tabella hash per la mappatura degli ASN.
* Lista di adiacenza per la costruzione del grafo.
* Struct per associare destinazione e frequenza (peso) dell'arco.
* Ricerca *BFS* per l'individuazione della componente connessa massimale.

### 2.5 Complessità attesa:
Il tempo richiesto per la costruzione del grafo dovrebbe essere lineare rispetto alla dimensione dei vettori di input. Il tempo richiesto per la ricerca della componente connessa massimale dovrebbe essere $O(V+E)$, dove $V$ è il numero di nodi ed $E$ il numero di archi del grafo. 

### 2.6 Casi limite:
Il modulo deve gestire i casi limite come: input non accettabili, input vuoto, input vettore singolo (nodo senza archi), frequenza degli archi troppo elevata (*overflow*, usare interi a 64 bit).Nel caso di componenti connesse massimali non uniche selezionare la componente connessa la cui somma dei pesi degli archi è maggiore ed a ulteriore parità di nodi e di somma dei pesi, si seleziona la componente che contiene il nodo con l'ASN originale numericamente più basso.

### 2.7 Interazione con gli altri moduli:
Il modulo riceve in input vettori provenienti dal modulo **DataLoader** e deve fornire le informazioni strutturali del grafo a **General**. Inoltre deve fornire l'accesso a tutte le informazione del grafo al modulo **Solver**.

## Appendice 2: Dettagli di implementazione ASGraph

### (a) Tipi di dato ed eccezioni

- `NodeId`: è un `uint32_t`, usato per gli indici interni dei nodi, interi consecutivi da 0 a n-1.

- `Weight`: è un `uint64_t`, usato per il peso (frequenza) degli archi nel grafo.

- `Edge`: struttura di un elemento della lista di adiacenza. Ha una destinazione e una frequenza.

- `Component`: struttura che rappresenta una componente connessa del grafo. Composta da un vettore di NodeId (gli ASN appartenenti alla component), `edgeCount` che conserva il numero di archi nella componente e `totalWeight` che tiene traccia del peso totale.

### (b) Interfaccia pubblica

- `addPath`: prende in input un ASPath fornito da DataLoader, aggiunge il path al grafo. Per ogni ASN crea il nodo (se non è già presente) e registra l'arco Edge (se ammissibile)

- `numNodes`, `numEdges`, `pathsAdded`, `pathsRejected`: contatori rispettivamente di numero di nodi nel grafo, numero di archi nel grafo, paths aggiunte e paths rifiutate.

- `largestComponent`: è una component, ed è la massimale secondo i criteri specificati.

- `inLargestComponent`: prende in input un NodeId e restituisce true se l'ASN corrispondente si trova all'interno della componente massimale.

- `edgeWeightDistribution`: restituisce una mappa frequenza -> numero di archi che hanno quella frequenza (ordinata per frequenza crescente; le frequenze senza archi non compaiono). Il conteggio e' calcolato e conservato dal grafo, aggiornato a ogni inserimento: la chiamata non scorre il grafo, costa O(D log D) con D = valori distinti di frequenza.

- `findNode`: prende in input un ASN e un NodeID, cerca l'indice dell'ASN, ritorna false se l'ASN non e' nel grafo.

- `asnOf`: prende in input un NodeId e resituisce l'ASN corrispondente.

- `neighbors`: prende in input un NodeId, restituisce un vettore di Edge al cui interno si trovano tutti i vicini del NodeId all'interno del grafo.

- `degree`: prende in input un NodeId, restituisce la lunghezza del vettore `neighbors` corrispondente.

- `edgeWeight`: prende in input due NodeId u e v e restituisce il peso dell'arco u-v se esiste.

### (c) Stato interno

- `asnToId_`: tabella hash: da ASN a NodeId, si ha una corrispondenza biunivoca.

- `idToAsn_`: tabella che associa ad ogni NodeId l'ASN corrispondente.

- `adj_`: vettore di liste di adiacenza, una lista di Edge per ogni nodo.

- `largest_`: la componente massimale.

- `EdgeSlots`: struttura che indica la posizione dell'arco nelle liste di adiacenza dei suoi due estremi, serve ad aggiornare la frequenza in O(1) invece di scorrere la lista. Contiene `posInLow` (posizione in `adj_[estremo con indice minore]`) e `posInHigh` (posizione in `adj_[estremo con indice maggiore]`).

- `edgeSlots_`: tabella hash. Abbina ogni arco al corrispettivo `EdgeSlots`. Ogni arco u-v viene identificato con un intero a 64 bit, dove nei primi 32 viene messo il NodeId minore tra u e v, e nei secondi 32 viene messo quello rimanente. Si associa dunque ad ogni intero a 64 bit rappresentate un arco la corrispettiva struttura `EdgeSlots` che individua la posizione dell'arco nella lista di adiacenza di u e in quella di v. 

- `inLargest_`: vettore. Per ogni NodeId: 1 se appartiene a largest, 0 altrimenti.

### (c) Funzioni interne

- `getOrCreateNode`: prende in input un ASN, lo trasforma nel suo indice e lo inserisce nella tabella hash `asnToId`, `idToAsn` e in `adj_`, inizializzando una lista vuota.

- `addEdgeOccurrence`: prende in input due nodi u e v. Nel caso in cui l'arco u-v non sia presente nella lista di adiacenza, lo aggiunge con frequenza 1, memorizzando la posizione in `edgeSlots_` e incrementando il contatore degl numero di archi. Nel caso in cui l'arco è già presente (lo controlliamo tramite edgeSlots_ con tempo O(1)), aggiorna la frequenza di entrambi gli archi (sempre con costo costante).

- `computeLargestComponent`: tramite una BFS iterativa fatta partire dai nodi non ancora visitati, esplora ogni componente connessa. Il vettore `nodes` fa da coda della BFS e, alla fine, anche da elenco dei nodi della componente. È iterativa, e non ricorsiva, per non rischiare un overflow dello stack su componenti molto grandi. Ogni arco viene contato una sola volta: quando si accede dall'estremo con indice minore. Vince la componente con più nodi, a parità quella con la somma dei pesi maggiore, a parità si seleziona la prima individuata. Marca con 1 in `inLargest_` tutti i nodi che gli appartengono. Le informazioni riguardanti la componente connessa massimale rimangono valide fino a che il grafo non subisce modifiche, per questo viene aggiunta `cacheValid_`, che è true se il grafo è aggiornato e la componente massimale valida, false altrimenti. In questo ultimo caso prima di ricavare informazione riguardanti la componente massimale sarà necessario ricalcolarla con `computeLargestComponent`. Questo fa sì che il calcolo non debba essere svolto ogni volta che si acceda a dati sulla componente massimale.

## 3. Modulo di risoluzione (Solver)

Calcola il cammino minimax tra i nodi dati e il numero di cammini ottimali.

### 3.1 Input:
Il modulo deve ricevere in input il codice di due AS dei quali si vuole calcolare peso e numero dei cammini *minimax*.

### 3.2 Output:
Il modulo dovrà restituire in output: 
* Il peso del cammino *minimax* ottimale.
* Limite inferiore del numero di cammini *minimax* totali.
* Il numero esatto dei cammini *minimax* con lunghezza minima.
* La sequenza effettiva dei nodi di uno dei cammini ottimali.

### 3.3 Funzionalità richieste:
Il modulo deve:
* Trovare il cammino ottimale tra `ASNi` e `ASNj` dove il costo di un cammino è definito come il massimo peso tra i pesi degli archi attraversati dal cammino. Dunque vogliamo cercare il cammino tra `ASNi` e `ASNj` con il costo minore.
* Contare il numero di cammini tra `ASNi` e `ASNj` che hanno tale costo (questo va fatto parallelamente alla ricerca del cammino ottimale).

### - Approfondimento sul conteggio di cammini ottimali:
Nel conteggio si presenta un problema dovuto alla complessità attesa: contare il numero esatto di cammini ottimali parallelamente alla ricerca in tempo lineare è impossibile e invece implementare un conteggio separato alla ricerca prevederebbe tempo esponenziale, se non fattoriale. L'algoritmo descritto nella specifica non conta TUTTI i cammini di costo minimo, ma rappresenta un limite inferiore. I motivi sono due:

* Prefissi non ottimali: con il massimo (*Dijkstra* modificato), a differenza della somma (*Dijkstra* classico), un cammino ottimale può avere prefissi non ottimali, perché l'arco più pesante "copre" i pesi precedenti. Esempio: archi `1-2 (1), 1-3 (2), 2-4 (3), 3-4 (4), 4-5 (10)`. I cammini `1-2-4-5` e `1-3-4-5` pesano entrambi 10, ma il secondo non viene contato.

* Parità di distanza: se due nodi hanno la stessa distanza *minimax* e sono collegati da un arco di peso pari a quella distanza, il risultato dipende dall'ordine di estrazione dalla coda.

Per aggirare questo problema il modulo prevede due versioni dell'algoritmo:
* Versione 1: conteggio classico parallelo alla ricerca. Questo restituisce un limite inferiore del numero di cammini minimax.
* Versione 2: conteggio dei cammini minimax CON LUNGHEZZA MINIMA (con lunghezza si intende il numero di nodi attraversati da quel cammino).

Entrambi i dati verrano poi presentati nell'analisi sperimentale.

### 3.4 Strutture dati, librerie e algoritmi necessari:
* Utilizzo dell'algoritmo di *Dijkstra* modificato: durante la ricerca i pesi degli archi non andranno sommati come nel caso classico, ma andrà conservato solo il massimo peso degli archi attraversati.
* Coda di priorità per la ricerca con *Dijkstra*.
* Vettori dinamici per la memorizzazione delle distanze *minimax*, dei contatori dei cammini e dei padri (per memorizzare la strada percorsa).

### 3.5 Complessità attesa:
Il tempo richiesto per la ricerca del cammino ottimale è $O((V + E) \log V)$, dove $V$ è il numero di nodi ed $E$ il numero di archi esplorati. Poiché il conteggio del numero di cammini ottimali avviene parallelamente durante la fase di rilassamento degli archi, la complessità del conteggio è assorbita da quella della ricerca, mantenendo il tempo totale di esecuzione a $O((V + E) \log V)$.

### 3.6 Casi limite:
Il modulo dovrà gestire i casi limite: input non validi (ASN non validi, ASN non presenti nel grafo), grafo vuoto, nodi sorgente e destinazione coincidenti (che devono restituire costo 0 e 1 cammino ottimale), nodi di input validi, ma appartenenti a componenti connesse separate (che devono restituire l'assenza di percorsi), e il potenziale overflow matematico per il numero di cammini ottimali.

### 3.7 Interazione con gli altri moduli:
Il modulo deve accedere all'interfaccia di **ASGraph** per consultare il grafo e ricavare tutte le informazioni relative ad esso. Inoltre deve interagire con **General**, al quale dovrà fornire l'output.

## Appendice 3: Dettagli di implementazione Solver

### (a) Tipi di dato ed eccezioni

- `SolveStatus`: un'enumerazione che codifica i cinque possibili esiti di una ricerca di cammino minimax. `Ok`: cammino trovato con successo; `NoPath`: gli ASN esistono nel grafo, ma appartengono a componenti connesse diverse; `InvalidASN`: almeno uno dei due ASN è 0; `EmptyGraph`: il grafo è vuoto; `NodeNotFound`: almeno uno dei due ASN non è presente nel grafo.

- `CountVersion`: un'enumerazione che indica il tipo di conteggio da calcolare: `Classic`, `MinLength`, `Both`.

- `MinimaxResult`: struttura che rappresenta l'esito di una ricerca minimax tra due ASN.
    - `Status`: stato della ricerca.
    - `source` e `target`: i due ASN su cui è stata condotta la ricerca.
    - `weight`: peso del cammino minimax trovato.
    - `path`: vettore di ASN che rappresenta la sequenza di ASN di uno dei cammini minimax trovati.
    - `nodesSettled`: nodi estratti dalla coda.
    - `edgesExamined`: archi esaminati.
    - `classicCount`: numero di cammini minimax contati durante la ricerca.
    - `classicComputed`: true se il conteggio è stato completato.
    - `classicCountSaturated`: true se il conteggio ha superato 2^64-1. In tal caso classicCount vale 2^64-1 ed e' solo un limite inferiore del valore calcolato.
    - `minLengthCount`, `minLengthComputed`, `minLengthCountSaturated`: come nel caso classic.
    - `minLengthPath`: vettore di ASN che rappresenta la sequenza di ASN di uno dei cammini minimax con lunghezza minima trovati.

- `Solver`: riferimento al grafo.

### (b) Interfaccia pubblica

- `solve(source, target)`: effettua la ricerca del cammino minimax da `source` a `target`.

### (c) Stato Interno

- `dist`: vettore che associa ad ogni nodo la corrispettiva distanza minimax temporanea dalla sorgente.

- `parent`: vettore. Si salva in `parent[v]` l'indice del nodo predecessore da cui si è arrivati a `v` per ottenere il valore ottimale attualmente salvato in `dist[v]`.

- `reached`: vettore di flag booleani. Per ogni nodo: 1 se è già stato raggiunto dalla ricerca, 0 altrimenti.

- `settled`: vettore di flag booleani. Per ogni nodo: 1 se è già stato estratto dalla coda di priorità, 0 altrimenti.

- `count`: vettore. `count[i]` è il numero di cammini ottimali verso l'i-esimo nodo.

- `saturated`: vettore di flag booleani. `saturated[i] = true` se e solo se `count[i]` e' andato in overflow.

### (d) Funzioni interne

- `saturatingAdd`: somma con saturazione. Se il risultato supera il massimo, 'overflow' diventa true e il risultato resta al valore massimo.

- `countMinLength`: funzione che calcola il numero di cammini minimax di lunghezza minima. Per farlo utilizza una ricerca BFS sul sottografo formato dagli archi di peso minore o uguale al peso minimax `W` trovato da solve. Questo funziona perchè nessun cammino può costare meno di `W`, quindi un cammino che usa solo archi di peso minore o uguale a `W` pesa esattamente `W`. Dunque i cammini ottimi sono tutti e soli i cammini presenti nel sottografo considerato. Il funzionamento è il seguente: quando un nodo nuovo `v` viene incontrato a partire da un parente `u`, si copia il contatore di cammini ottimali di `u` in `v`. Se `v` era gia stato trovato da un nodo allo stesso livello di `u` si aumenta il contatore di `v`. Se `v` era già stato trovato da un nodo ad un livello minore di `u`, allora l'arco `u-v` viene ignorato, in quanto passando di lì la lunghezza aumenterebbe. Se il peso dell'arco `u-v` è maggiore strettamente di `W`, l'arco viene ignorato. Alla fine, `count[target]` conterrà il numero di cammini minimax di lunghezza minima trovati da `source` a `target`. 

## 4. Modulo di analisi (General)

Si occupa di coordinare i moduli, raccogliere dati e tempistiche e di fornire all'utente l'interfaccia finale.

### 4.1 Compiti principali del modulo

* Coordinare il flusso di esecuzione (parsing, cotruzione del grafo, ricerca e conteggio cammini minimax,...).
* Raccogliere i dati strutturali della rete (numero di nodi, numero di archi, distribuzione della frequenza degli archi).
* Misurare la tempistica di esecuzione (totale e dei vari step).
* Raccogliere per ogni query i dati: costo del cammino *minimax* e numero di percorsi ottimi individuati.

### 4.2 Input:
Il modulo deve ricevere in input:
* uno o potenzialmente più file `.bz2` dei path AS.
* una o potenzialmente più coppie di ASN dei nodi su cui svolgere l'analisi.

### 4.3 Output:
Il modulo dovrà restituire in output un'interfaccia di accesso ai dati dell'analisi sperimentale. In particolare, l'interfaccia da linea di comando dovrà essere così composta:

\- ASGraph Solver - analisi sperimentale sulla topologia delle reti di Autonomous Systems

Dataset indicato: *nome file dataset* \
Caricamento completato: *nome file dataset, se il caricamento è andato a buon fine* \
Cammini letti: *n cammini letti* (righe scartate: *n righe scartate*)

\- Analisi Strutturale del grafo -

Numero nodi: *numero nodi* \
Numero archi: *numero archi* \
Tempi: DataLoader: *tempo di esecuzione*, ASGraph: *tempo di esecuzione*, totale: *tempo di esecuzione*

\- Menu di scelta -

1) Nuova query sul grafo corrente
2) N query randomiche sul grafo corrente
3) Carica un altro file `.bz2`
4) Esporta le statistiche
0) Esci

In particolare:
* l'opzione 1. dovrà a sua volta proporre le opzioni:

    1) Inserimento manuale degli ASN
    2) Inserimento randomico degli ASN (dalla componente connessa massimale)
    0) Annulla

    Una volta terminata l'esecuzione dovranno essere visualizzati:

    \- Analisi della Query -

    Coppia estratta: ASNi e ASNj \
    Query tra ASNi e ASNj (casuale)

    Peso del cammino minimax \
    Numero cammini minimax (limite inferiore) \
    Numero cammini minimax piu' corti (conteggio esatto) \
    Lunghezza dei cammini minimax più corti \
    Tracciato di uno dei cammini minimax ottimali: ASNi -> ASNi2 -> ... -> ASNj \
    Tempo di esecuzione del Solver \

* l'opzione 2. dovrà chiedere in input il numero di query da effettuare.

    Una volta terminata l'esecuzione dovranno essere visualizzati:

    \- Analisi del batch -

    Query eseguite \
    Seme del generatore casuale \
    Tempo medio per query \
    Tempo minimo \
    Tempo massimo \
    Tempo totale \
    Peso minimax medio \
    Lunghezza media dei cammini piu' corti \

* l'opzione 3. dovrà chiedere il percorso file del nuovo dataset e poi, dopo che il grafo è stato aggiornato, riproporre l'interfaccia da capo.

* l'opzione 4. dovrà chiedere all'utente il nome con cui salvare i file in esportazione: *name*. Successivamente creare 5 file:
    * *name*_summary.txt con struttura:
    
        dataset_files: *files di dataset caricati* \
        paths_read: *numero di cammini letti* \
        paths_added: *numero di cammini aggiunti al grafo* \
        paths_rejected: *numero di cammini rifiutati* \
        lines_skipped: *numero di righe del dataset saltate* \
        nodes: *numero di nodi nel grafo* \
        edges: *numero di archi nel grafo* \
        largest_component_nodes: *numero di nodi nella componente connessa massimale* \
        largest_component_edges: *numero di archi nella componente connessa massimale* \
        queries_single: *numero di queries singole avviate* \
        queries_batch: *numero di batches di queries avviati*

    * *name*_graph.txt che rappresenta il grafo nella sua interezza. Deve avere il seguente formato per ogni riga:

        `ASNi | ASNj | peso dell'arco ASNi-ASNj`

    * *name*_distribution.txt dove viene riportata la distribuzione della frequenza degli archi in ordine crescente (da 1 a *max*, dove *max* è il massimo tra i pesi degli archi presenti nel grafo). Deve avere il seguente formato per ogni riga:

        `peso n | numero di archi con peso n`

    * *name*_queries.txt con struttura:

        \- Query numero *k* - (per la k-esima query singola)

        Origine dei nodi: (*random/manuale*) \
        Source: *ASNi* \
        Target: *ASNj* \
        Esito della query: (*positivo/errore*) \
        Peso cammino minimax ottimale: \
        Numero cammini minimax ottimali (limite inferiore): \
        Numero cammini minimax ottimali più corti: \
        Path di un cammino minimax ottimale più corto: *ASNi -> ... -> ASNj*

        \- Batch numero *l* - (per la l-esima batch di queries)
        
        Query eseguite: \
        Query andate a buon fine: \
        Seme del generatore casuale: \
        Tempo medio per query: \
        Tempo minimo: \
        Tempo massimo: \
        Tempo totale: \
        Peso minimax medio: \
        Lunghezza media dei cammini piu' corti:
    
    * *name*_timings.txt con struttura:
        
        Tempo di esecuzione di DataLoader:
        Tempo di esecuzione di ASGraph:
        Tempo di esecuzione di Solver nella query numero *i*:
        Tempo totale di esecuzione:


### 4.4 Funzionalità richieste:
Il modulo deve:
* Gestire l'input: sarà necessario controllare se l'utente ha avviato il programma fornendo un file (ad esempio digitando nel terminale `./ASGraph_Solver dataset.bz2`). Se l'utente lancia il programma "a vuoto" (solo `./ASGraph_Solver`), **General** dovrà rilevare l'assenza del parametro e attivare la modalità interattiva, stampando a schermo una richiesta come: "`Nessun dataset rilevato. Inserisci il percorso del file .bz2: `", richiedendo quindi all'utente di inserire un percorso file nel quale si trova il file `.bz2`.
* Avviare **DataLoader** passandogli il file `.bz2`.
* Avviare **ASGraph** passandogli l'output di **DataLoader**, vettore per vettore.
* Una volta finito di costruire il grafo, avviare **Solver** passandogli i due ASN richiesti in input.
* Raccogliere tutti i dati provenienti da **ASGraph** e **Solver** (numero di nodi, numero di archi, distribuzione della frequenza degli archi, il peso del cammino minimax ottimale, lower bound del numero di cammini minimax totali, il numero esatto dei cammini minimax con lunghezza minima, la sequenza effettiva dei nodi di uno dei cammini ottimali).
* Calcolare i tempi di esecuzione di ogni modulo e di tutto il processo.
* Fornire i dati all'utente tramite l'interfaccia descritta nella sezione 4.3.
* Gestire gli errori provenienti dagli altri moduli presentandoli all'utente.

### 4.5 Strutture dati, librerie e algoritmi necessari:
* Libreria `chrono` per calcolare i tempi di esecuzione in millisecondi/microsecondi.
* Libreria `random` per estrarre in modo statisticamente uniforme gli indici da passare al **Solver** durante i test automatizzati.
* Librerie `iostream` e `limits` per la gestione sicura dell'input da tastiera: permettono di utilizzare `std::cin.clear()` e `std::cin.ignore()` per resettare lo stato di errore e svuotare il buffer quando l'utente inserisce tipi di dato sbalgliati (es. lettere al posto di numeri), prevenendo loop infiniti del terminale.
* Variabili `std::string` per catturare l'input da tastiera e struct/vettori di supporto temporanei per immagazzinare i risultati delle esecuzioni in batch prima di scriverli su file.

### 4.6 Complessità attesa:
La complessità di **General** dipende esclusivamente da cosa l'utente decide di chiamare:
* Gestione Menù e I/O: $O(1)$ per le operazioni di stampa e navigazione a schermo.
* Query Singola: la complessità è dominata da quella del **Solver**, ovvero $O((V+E)\log V)$.

### 4.7 Casi limite:
* Input utente non valido: il modulo deve gestire l'inserimento in input di lettere invece di numeri (ripulendo il buffer di input e riproponendo la richiesta senza crashare), di ASN non accettabili o di ASN non presenti nel grafo, catturando l'errore e avvisando l'utente. Inoltre deve controllare che il file in input abbia estensione `.bz2`.
* Estrazione casuale isolata: i nodi estratti randomicamente non devono essere "estratti a vuoto" (numeri interi generici fino a 4 miliardi), ma vincolati agli ASN validi di **ASGraph**. Inoltre, per evitare che test automatizzati massicci restituiscano sempre "`nessun cammino trovato`", la randomizzazione dovrebbe pescare solo nodi appartenenti alla componente connessa massimale.

### 4.8 Interazione con gli altri moduli:
Il modulo interagisce con tutti gli altri, istanziando e distruggendo gli oggetti di **DataLoader**, **ASGraph** e **Solver**, passando gli input e output tra di loro e interrogando i metodi const in sola lettura di ogni modulo per recuperare i dati e impacchettarli nei report finali.

## Appendice 4: Dettagli di implementazione General

### (a) Tipi di dato ed eccezioni

- `LoadRecord`: struct che contiene esito del caricamento di un file e messaggio d'errore, file, contatori di cammini e righe, dimensioni del grafo dopo il caricamento e tre tempi in nanosecondi (DataLoader, ASGraph, totale).

- `QueryOrigin`: enumerazione che indica da dove provengono gli ASN (scelta manuale o randomica).

- `QueryRecord`: struct che contiene origine, risultato del Solver, tempo della query.

- `BatchSummary`: struttura dati che raccoglie i risultati aggregati di un'esecuzione multipla di query casuali. Memorizza il numero di query richieste ed eseguite, l'esito dell'operazione, il seme del generatore, il tempo complessivo impiegato e le statistiche medie calcolate sull'intero lotto.

- `NetworkStats`: struttura dati che raccoglie le metriche topologiche e strutturali aggregate della rete corrente (`graph_`), tra cui il numero totale di nodi e archi, le statistiche sui gradi dei nodi, i pesi minimo/medio/massimo degli archi e le dimensioni della componente connessa massimale.

- `ExportResult`: struttura dati restituita dall'operazione di esportazione. Memorizza l'esito booleano (ok), l'eventuale messaggio di errore (error), il prefisso adottato e i percorsi dei quattro file generati su disco.

### (b) Interfaccia pubblica

- `General(in, out, err)`: costruttore della classe che accetta flussi di input e output sostituibili (per default std::cin, std::cout e std::cerr).

- `run`: gestisce il flusso principale dell'applicazione. Se viene fornito un percorso iniziale lo carica subito, altrimenti lo richiede all'utente; avvia poi il menu interattivo (query minimax, riepilogo statistiche, caricamento di nuovi dataset) e restituisce un codice di uscita (0 in caso di terminazione regolare, diverso da 0 in caso di errore).

- `loadDataset(filename)`: carica un file .bz2 e ne aggiunge i cammini al grafo attuale (DataLoader
-> ASGraph, un vettore alla volta). Verifica prima l'estensione del file ed esegue l'inserimento su una copia temporanea del grafo: se si verifica un errore di lettura o formato, la copia viene scartata e il grafo originale resta intatto. Al termine aggiorna il grafo, forza subito il calcolo della componente connessa massimale e registra i tempi impiegati.

- `runQuery(source, target)`: esegue una ricerca di cammino minimax tra source e target tramite Solver, registra l'interrogazione nello storico e restituisce il MinimaxResult ottenuto.

- `randomPair()`: estrae una coppia di ASN distinti con distribuzione uniforme selezionandoli esclusivamente dalla componente connessa massimale, garantendo così che tra i due nodi esista sempre almeno un percorso.

- `graph()`: accessorio in sola lettura (const) che restituisce un riferimento costante all'oggetto ASGraph corrente.

- `loads()`: accessorio in sola lettura che restituisce lo storico dei caricamenti effettuati (con contatori e tempi di esecuzione).

- `queries()`: accessorio in sola lettura che restituisce lo storico delle query minimax eseguite.

- `hasBz2Extension(filename)`: funzione che verifica se il nome del file termina con l'estensione .bz2, restituendo true in caso affermativo e false altrimenti.

- `formatPath(path)`: funzione che converte una sequenza di ASN (ASPath) in una stringa formattata leggibile pronta per la stampa.

- `runRandomQueries(count)`: è un metodo pubblico per eseguire un batch di interrogazioni casuali.

- `computeStats()`: ispeziona graph_ e la sua componente connessa massimale per calcolare e restituire un'istanza di NetworkStats popolata con tutte le statistiche strutturali della rete.

- `exportStats(prefix)`: esporta su disco lo stato del grafo e della sessione creando 4 file a partire dal prefisso fornito (<prefisso>_summary.txt, <prefisso>_graph.txt, <prefisso>_queries.txt, <prefisso>_timings.txt). Verifica preliminarmente che il grafo non sia vuoto e che il prefisso sia valido, scrive ciascun file controllando lo stato degli stream di output per intercettare eventuali errori di I/O e restituisce il corrispondente ExportResult. 

### (c) Stato Interno

- `graph_`: istanza di ASGraph che conserva la topologia corrente della rete (nodi, archi e relative frequenze).

- `datasetFiles_`: vettore di stringhe che elenca i percorsi dei dataset .bz2 importati nella sessione.

- `loads_`: vettore che memorizza lo storico statistico di ogni caricamento effettuato (cammini aggiunti, scartati, numero di nodi/archi e tempi impiegati).

- `queries_`: vettore che raccoglie lo storico di tutte le ricerche minimax eseguite tramite runQuery (coppia richiesta, risultato MinimaxResult e tempo di calcolo).

- `processNanos_`: accumulatore intero che misura il tempo totale di elaborazione (somma dei tempi di caricamento dei dataset e di esecuzione delle query) in nanosecondi.

- `eof_`: flag booleano che segnala la fine dello stream di input (EOF o fallimento irreversibile in lettura).

# Test

Una volta compilato, eseguire l'applicativo con `./ASGraph_Solver percorso/al/dataset.bz2` o `./ASGraph_Solver dataset_test.bz2` per eseguirlo sul dataset di test. Nel secondo caso i risultati attesi sono riportati nei file:

- `risultati_attesi.txt`
- `archi_attesi.txt`
- `distribuzione_attesa.csv`