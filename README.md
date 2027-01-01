# HellGate Remastered

Progetto C++ per Unreal Engine 5.9.0 su Windows. Puoi muoverti in prima persona, correre, camminare lentamente, accovacciarti, saltare, usare la torcia e stringere la visuale nella mappa di prova del motore. All'avvio compaiono un cubo raccoglibile, una piccola chiave di prova, una porta che richiede la chiave, due bersagli cubici e un nemico di prova che insegue e danneggia il personaggio. Puoi sparare con una pistola di prova senza modello visibile e ricaricarla. L'interfaccia mostra fiato, scorte, chiave, munizioni, bersagli, nemici eliminati e vita. Sono disponibili solo i sorgenti.

## Requisiti

- Windows 64 bit e Unreal Engine 5.9.0
- Visual Studio con il carico di lavoro Sviluppo di giochi con C++ e Windows SDK

## Apertura del progetto

1. Dal menu contestuale di `HellGateRemastered.uproject` genera i file di progetto di Visual Studio.
2. Compila `HellGateRemasteredEditor` in configurazione `Development Editor` per Win64.
3. Apri `HellGateRemastered.uproject`. La mappa iniziale è `/Engine/Maps/Templates/Template_Default`.
4. Premi **Play** e fai clic nella finestra di gioco.

## Comandi

- **WASD** per muoverti
- **Mouse** per orientare la visuale
- **Spazio** per saltare
- **Maiusc sinistro** per correre finché hai fiato
- **F** per accendere o spegnere la torcia
- **Ctrl sinistro** per camminare lentamente
- **C** (tenuto premuto) per accovacciarti
- **E** per raccogliere cubo e chiave o aprire la porta quando sono davanti alla visuale
- **Tasto sinistro del mouse** per sparare ai bersagli
- **R** per ricaricare la pistola di prova
- **Invio** per ricominciare dopo la sconfitta
- **Tasto destro del mouse** per stringere la visuale
- **Esc** per terminare la prova nell’editor
