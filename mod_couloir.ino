/*
  MAJ 6.1 (02/09/25):
    Changement du capteur PIR, mise à jour des codes.
    Ajout du code du pir en plus
    Changement de l'envoi des données -> EN ATTENTE, PAS CE QUE JE VEUX, ON ENVOI RIEN !!!!!
    Ce code envoie un nombre sur 24 bits, que RFLink interprétera comme un code EV1527.
      Les 8 bits hauts = type
      Les 12 bits bas = valeur
    Dans les logs RFLink tu verras des trames du style :
      20;XX;EV1527;ID=05;SWITCH=4D2;CMD=ON;
      Ici :
      ID=05 correspond à ton type (5 dans l’exemple).
      SWITCH=4D2 correspond à ta valeur en hexadécimal (0x4D2 = 1234).

  Version 6.0/2021
  MAJ 6.0 :
    Ajout d'un rubant led sur le relais.
    Désactivation de inter livolo
    Envoi de la luminosité et Rf reçu pat RF433.
    
  MAJ 5.0 :
    Changement des interrupteurs en livolo tactile.
    Suite a des pb, on passe en commande RF des inter.
    Remise en place de la LDR dans le capteur sur le module.
    
  MAJ 4.0 :
    Ajout d'une LDR dans le capteur de présence.
    Enlèvement de la LDR du module.
    Changement du programme edn concéquence.
    
  Programme de gestion des PIR du Hall et Couloir
  Peu allumer la vitrine et le couloir
  1 fct :
    test si porte ouverte en premier puis pir hall
      allume la vitrine tant que presence devant pir
  2 fct :
    test si presence devant pir hall durant 60s
      allume la vitrine tant que presence devant pir
  3 fct :
    Test pir couloir si OK 
      allume lumiére 10s puis test presence.
      On remplace le recepteur RF par un relais.
      Test de luminosité.
  4 fct :
    Test d'appuie sur BP
      Vitrine allumée -> on eteint
      sinon on allume.
        
*/

#include secret.h
#include <RCSwitch.h>
//#include "HRCSwitch.h"
//#include <Livolo.h>

RCSwitch mySwitch = RCSwitch();
byte trport = 10;                       // port of 433-transmitter
// Livolo livolo(trport);                  // transmitter connected to pin trport
// Couloir telecommande -> 6 - remoteID:25501 - key code:72


#define RX_PIN 		   2	// The receiver pin.
#define tempsexec    10000 // Temps d'exécution 20s.
#define tempscoul    8000  // Temps de présence dans le couloir
#define temppcoul    1000  // Temps de présence dans le couloir avant allumage
#define bouton       9 // pin du bouton b0
#define LEDR         13  // LED used to blink when volume too high
#define LEDV         12  // LED used to blink when volume too high
#define lum_ambiante 940  // Lumière ambiante -> 1000 si plus sombre
#define lum_allume   100  // Lumiére allumée -> 0 si plus lumineux
#define relais1      8   //relais
#define lum          "1"  // code rf pour la luminosité
#define rfr          "2"  // code rf pour code rf reçu
#define ERRORCODE    "9"  // code rf pour les erreurs

// ----- Variables -----

boolean porte = false;  // false si la porte n'a pas été ouverte.
boolean hall = false;   // false si le pir du hall n'a pas été activé.
boolean couloir = false;      // True si le PIR du couloir est activé
boolean fincouloir = true;   // true si on est sortie du mode presence
boolean bp = false;     // false si bp non actif
boolean bp_flag = false;  // inverse la commande à l'appuie du bp
boolean RF = false;     // Si Rf présente
boolean vitrine = false;  //flag pour ne pas allumer plusieurs fois la vitrine
//boolean avitrine = false;  //commande pour allumer la vitrine true=on allume, false=on eteint.
boolean presenceH = false;  // flag pour déterminer la présence dans le hall
boolean presenceC = false;  // flag pour déterminer la présence dans le couloir
//boolean hallP = false;  // flag pour valider une détection du pir hall
boolean tallume = false; // flag pour ne pas remettre le temps à 0
boolean entree = false;  // pour dire que l'on sort.
long temps = 0;        // Temps d'exécution
long tempsP = 0;        // Temps de présence
long tempsA = 0;        // Temps avant d'allumer
long tempsC = 0;        // Temps de présence dans le couloir
unsigned long value = 0;              //retour RF
//const unsigned long pir_hall = 5592405;      //pir hall
//const unsigned long pir_couloir = 10191495;  //5264467 pir couloir
//const unsigned long biscoul =1398101;        //5264467 pir couloir2 secours
int   port = A0;    // port pour photoresistance
int   valeur = 0;         // Valeur du port A0
float vin = 0;          // Valeur en volt
//char textBuff = '';      // pour le case
int cpt = 0;                // compteur d'envoi pour la luminosité

void setup() {
  digitalWrite(relais1, HIGH);
  Serial.begin(115200);
  mySwitch.enableReceive(0);  	// Receiver on inerrupt 0 => that is pin #2
  mySwitch.enableTransmit(trport);  // Using Pin #10
  pinMode(bouton, INPUT);        // button
  pinMode(LEDR, OUTPUT);       // sets the ledPin to be an output
  pinMode(LEDV, OUTPUT);
  pinMode(relais1, OUTPUT);     // initialise le port pour le relais.
  Serial.println("Hello ! C'est parti ...");
  
}

void rfEvent() {             // Test si nouveau signal RF
  porte=false;
  hall=false;
  couloir=false;
  bp=false;

if (mySwitch.available()) {
  value = mySwitch.getReceivedValue();
  RF = true;                    // J'ai une valeur
  //sendData(value,atoi(rfr));    // envoi code reçu sur 32000
  valeur = analogRead(port);
  //sendData(int(valeur), atoi(lum));
  switch (value) {
  case ctc_porte:
    porte = true;
    break;
  case pir_hall:
    hall = true;
    break;
  case pir_couloir: 
    couloir = true;
    valeur = analogRead(port);
    // convertit l’entrée en volt 
    vin = (valeur * 5.0) / 1024.0;
    break;
  case biscoul:
    couloir = true;
    break;
  case Con:
    vitrine = true;
    break;
  case Coff: 
    vitrine = false;
    break;
  case bp_vit: 
    bp = true;
    break;
  }
  //Serial.println(couloir);
} else {
  RF = false;
}

mySwitch.resetAvailable();
} // Fin du void

void sendData(long dataTosend, int dataType){
/*  long sum = atol(ERRORCODE);
  //if (RF) {
    //Serial.println(String(dataTosend));
    //Serial.println(String(dataType));
  
    if (dataTosend == sum) {
     // nothing to do sending error code
    } else {
      sum = dataTosend + dataType; // sending value added to topic offset
    }
  
  Serial.print("Sum>");
  Serial.println (String(sum));
  
  //sending value by RF
  mySwitch.send(sum,24);
  //delay(400);
  //}
*/
/*
    // Encodage : 8 bits type + 24 bits valeur
  //unsigned long code = ((unsigned long)dataType << 24) | (dataTosend & 0xFFFFFF);
  unsigned long code = ((unsigned long)dataType << 12) | (dataTosend & 0xFFF);

  mySwitch.setProtocol(1);     // Protocole compatible RFLink
  //mySwitch.send(code, 32);     // Envoi sur 32 bits
  mySwitch.send(code, 24);     // Envoi sur 32 bits

  Serial.print("Code envoyé: ");
  Serial.println(code);
*/

    // Découpage de la valeur en deux parties (ex. : 1019 et 1499)
  int partie1 = dataTosend / 10000; // 1019
  int partie2 = dataTosend % 10000; // 1499

  // Envoi du dataType
  mySwitch.send(dataType, 24);
  delay(100);

  // Envoi de la première partie
  mySwitch.send(partie1, 24);
  delay(100);

  // Envoi de la deuxième partie
  mySwitch.send(partie2, 24);
  //delay(2000);

  Serial.print("dataType: "); Serial.println(dataType);
  Serial.print("partie1: "); Serial.println(partie1);
  Serial.print("partie2: "); Serial.println(partie2);
}

void loop() {
  temps = 0;
  //cpt++;
  rfEvent();
  valeur = analogRead(port);
  /*if (cpt > 2000) {
    sendData(int(valeur), atoi(lum));
    Serial.print("LDR ");
    Serial.println(valeur);
    cpt = 0;
  }*/
  if (RF) {      
    Serial.print("Reçu ");
    Serial.println(value); 
    Serial.print("LDR ");
    Serial.println(valeur); 
    

    if (bp) { 
      if (!bp_flag) {
        bp_flag = true;            // Si appui sur BP et pas allumé, on allume la vitrine
        mySwitch.send(Con, 24);       // On allume
        Serial.println("ALLUME VITRINE");
        vitrine = true;
      } else {
        bp_flag = false;            // Si appui sur BP et allumé, on éteins la vitrine
        mySwitch.send(Coff, 24);       // On eteint
        
        Serial.println("ETEINT VITRINE");
        vitrine = false;
      } 
      mySwitch.resetAvailable();
    }
    
    if ((porte) ) {         // test si contact de porte 
      entree = true;                 // oui on valide le flag
      Serial.println("porte");
      //if (!presenceH) {              // On active le temps de présence min si ce n'est pas fait.        
        presenceH = true;
        tempsP=millis();            // on initialise le temsps
        mySwitch.send(Con, 24);          // C'est qu'on entre ou sort, on allume la vitrine
        vitrine = true;               // on valide vitrine
        entree = false;               // on RAZ variable suivante
        tallume = false;              // On desactive le temps d'attente
        Serial.println("ALLUME VITRINE");
      //}
//      temps = millis();             // On stock le temps actuel pour voir si on est dans les délais
//      mySwitch.send(Con, 24);       // On allume
//      Serial.println("ALLUME VITRINE");
//      delay(1000);                  // Delais pour fermer la porte.
      mySwitch.resetAvailable();
    }
    
    if ((hall) && (!vitrine)) {      // Si on est dans le hall sans la vitrine allumé
 //    hallP = true;
      if (!presenceH) {              // On active le temps de présence min         
        presenceH = true;
        tempsP=millis(); 
      
        if (!tallume) {               // On active le temps d'attente devant la vitrine
          tallume = true;
          tempsA=millis();
        }
        mySwitch.resetAvailable();
//        if (entree)  {                 // Si on avait la porte ouverte avant
//          Serial.println("entre");
//          avitrine = true;            // C'est qu'on entre, on allume la vitrine
//          //mySwitch.send(Con, 24);       // On allume
//          //mySwitch.send(5201, 24);   // On allume 
//          Serial.println("ALLUME VITRINE");
//          mySwitch.send(Con, 24);       // On allume
//          vitrine = true;               // on valide vitrine
//          entree = false;               // on RAZ variable suivante
//          tallume = false;
//        }
      hall=false;
      }
      mySwitch.resetAvailable();
    }
    if (couloir) {
      if (!presenceC) {              // On active le temps de présence min
        if (valeur >= lum_ambiante) {
          //Serial.print("Couloir ");Serial.println(value);Serial.println(fincouloir);
        //  Serial.print("valeur ");Serial.print(valeur);
          presenceC = true;
          fincouloir = false;
          tempsC=millis();
          digitalWrite(relais1, LOW);
          digitalWrite(LEDV, HIGH);
          //livolo.sendButton(25501, 72);
          Serial.println("ALLUME couloir");
        }
      }
      mySwitch.resetAvailable();
    }
    RF = false;
  } 
  
  if (presenceH) {                 // Si on et en detection de presence
    if ((tallume) && (millis() - tempsA > 60000)) {    // On vérifie que c'est juste la presence dans le hall
//      avitrine = true;            // Si le temps de presence dépasse les 1min30 on allume
      mySwitch.send(Con, 24);       // On allume
        Serial.println("ALLUME VITRINE");
      vitrine = true;
      tallume = false;            // On passe en mode présence, on desactive l'attente
      tempsA = 0;     
    }
    if ((hall) && (millis() - tempsP < tempsexec)) {    // presence hall 20s de passé, on est encore là ?
      //Serial.print("temps passé :");
      //Serial.println(millis() - tempsP);
      tempsP=millis();                                  // oui on réinitialise le temps
    } 
    if ((!hall) && (millis() - tempsP > tempsexec)) {   // Plus de détection, fin du temps de présence ?
      //Serial.println(millis() - tempsP);
      //Serial.println("ETEINT vitrine");
      presenceH = false;                 // Il n'y a plus personne
      tallume = false;
      tempsP = 0;
      mySwitch.send(Coff, 24);      // On éteint
      vitrine = false;
//      if (avitrine) avitrine = false;   // on demande l'extinction
    }
  hall=false;
  }  

  if (presenceC) {                                         // presence dans couloir
    if ((couloir) && (millis() - tempsC < tempscoul)) {    // 5s de passé ?
    //  Serial.print("temps passé couloir :");
    //  Serial.println(millis() - tempsC);
      tempsC=millis();                    // oui on réinitialise le temps
    } 
    valeur = analogRead(port);
    /*if ((valeur >= lum_ambiante) && (millis() - tempsC > temppcoul)) {   // Lumière éteinte et temps > 1.5 sec
        // On est dans le couloir mais la lumière ne s'est pas allumée  
          digitalWrite(relais1, LOW);
          digitalWrite(LEDV, HIGH);
          //livolo.sendButton(25501, 72);
          Serial.println("ALLUME couloir");
    }*/
    if ((!couloir) && (millis() - tempsC > tempscoul)) {
      presenceC = false;
      couloir = false;
      fincouloir = true;
      //tempsC = 0;
      digitalWrite(relais1, HIGH);
      digitalWrite(LEDV, LOW);
      //livolo.sendButton(25501, 72);
      delay(500);
      Serial.println("ETEINT couloir");
      delay(500);
      if (valeur <= lum_ambiante) {
        digitalWrite(relais1, HIGH);
        digitalWrite(LEDV, LOW);
        //livolo.sendButton(25501, 72);
        delay(500);
      }
    }
    //mySwitch.resetAvailable();
    value=0;
  } 
  //test lum couloir resté allumée
  //valeur = analogRead(port);
  //if ((!presenceC) && (valeur <= lum_ambiante)) { //personne mais lumière allumé
   //  }
}
