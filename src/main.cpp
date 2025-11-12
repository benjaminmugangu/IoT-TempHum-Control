#include <Adafruit_Sensor.h> // Bibliothèque pour capteurs Adafruit
#include <DHT_U.h>           // Bibliothèque pour capteur DHT
#include <WiFi.h>            // Bibliothèque pour la connexion WiFi
#include <PubSubClient.h>    // Bibliothèque pour le client MQTT
#include <ESP32Servo.h>      // Bibliothèque pour contrôler les servos avec ESP32

// Définition des broches
#define DHTPIN 12            // Broche du capteur DHT
#define LED 26               // Broche de la LED
#define SERVO_PIN 2          // Broche du servo moteur

// Paramètres du capteur DHT
#define DHTTYPE DHT11       // Type de capteur DHT (DHT11)
DHT_Unified dht(DHTPIN, DHTTYPE); // Initialisation du capteur DHT
uint32_t delayMS;            // Délai entre les lectures

// Initialisation du servo
Servo servo;                 // Création d’un objet Servo

// Informations de connexion WiFi et MQTT
const char* ssid = "Wokwi-GUEST";       // Nom du réseau WiFi
const char* password = "2345671111";              // Mot de passe (vide pour Wokwi)
const char* mqttServer = "broker.hivemq.com"; // Adresse du broker MQTT
const char* clientID = "esp32"; // ID client MQTT
const char* topic = "benjamin/Tempdata";  // Topic MQTT pour publier les données

// Variables pour le timing sans blocage
unsigned long previousMillis = 0;       // Temps précédent pour la temporisation
const long interval = 1000;             // Intervalle entre deux mesures (1 seconde)
String msgStr = "";                     // Chaîne de message à envoyer en MQTT
float temp, hum;                        // Variables pour température et humidité

// Création du client WiFi et MQTT
WiFiClient espClient;                  // Client WiFi
PubSubClient client(espClient);        // Client MQTT utilisant le WiFi

// Fonction pour se connecter au réseau WiFi
void setup_wifi() {
  delay(10);                           // Petit délai avant de commencer
  WiFi.begin(ssid, password);          // Connexion au WiFi
  while (WiFi.status() != WL_CONNECTED) { // Tant que non connecté
    delay(500);                        // Attendre 0.5 seconde
    Serial.print(".");                 // Afficher un point (progression)
  }
  Serial.println("");
  Serial.println("WiFi connecté");     // Afficher succès
  Serial.println("Adresse IP : ");
  Serial.println(WiFi.localIP());      // Afficher l'adresse IP locale
}

// Fonction pour se reconnecter au broker MQTT en cas de déconnexion
void reconnect() {
  while (!client.connected()) {        // Tant que non connecté
    if (client.connect(clientID)) {    // Tentative de connexion MQTT
      Serial.println("MQTT connecté"); // Connexion réussie
      client.subscribe("benjamin/lights"); // S'abonner au topic pour la LED
      client.subscribe("benjamin/servo");  // S'abonner au topic pour le servo
      Serial.println("Topics abonnés");  // Afficher succès abonnement
    } else {
      Serial.print("Échec, code erreur=");
      Serial.print(client.state());    // Afficher le code d’erreur
      Serial.println(" nouvelle tentative dans 5 secondes");
      delay(5000);                     // Attendre 5 secondes avant nouvelle tentative
    }
  }
}

// Fonction appelée lorsqu’un message MQTT est reçu
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message reçu sur le topic : ");
  Serial.println(topic);              // Affiche le nom du topic
  String data = "";                   // Chaîne pour stocker le message
  for (int i = 0; i < length; i++) {
    data += (char)payload[i];         // Reconstituer la chaîne reçue
  }
  Serial.println("Contenu : " + data); // Affiche le message reçu

  // Si le message concerne la LED
 if (String(topic) == "benjamin/lights") {
  data.toLowerCase(); // Convertit le message en minuscules
  if (data == "true") {
    digitalWrite(LED, HIGH); // Allume la LED
  } else {
    digitalWrite(LED, LOW);  // Éteint la LED
  }
}
  // Si le message concerne le servo
  else if (String(topic) == "benjamin/servo") {
    int degree = data.toInt();        // Convertir en entier (degrés)
    Serial.print("Déplacer le servo à : ");
    Serial.println(degree);           // Afficher la position demandée
    servo.write(degree);              // Déplacer le servo
  }
}

// Fonction setup exécutée au démarrage
void setup() {
  Serial.begin(115200);               // Initialiser la communication série
  dht.begin();                        // Démarrer le capteur DHT
  sensor_t sensor;                    // Objet capteur
  dht.temperature().getSensor(&sensor); // Initialiser capteur température
  dht.humidity().getSensor(&sensor);    // Initialiser capteur humidité
  pinMode(LED, OUTPUT);               // Définir la broche LED en sortie
  digitalWrite(LED, LOW);             // Éteindre la LED au démarrage

  servo.attach(SERVO_PIN);            // Attacher le servo à la broche définie
  servo.write(0);                     // Placer le servo à 0 degré

  setup_wifi();                       // Connexion au WiFi
  client.setServer(mqttServer, 1883); // Définir le serveur MQTT et port
  client.setCallback(callback);       // Définir la fonction de rappel pour MQTT
}

// Boucle principale exécutée en continu
void loop() {
  if (!client.connected()) {          // Si client MQTT déconnecté
    reconnect();                      // Reconnexion
  }
  client.loop();                      // Gérer la communication MQTT

  unsigned long currentMillis = millis(); // Lire le temps actuel
  if (currentMillis - previousMillis >= interval) { // Si délai écoulé
    previousMillis = currentMillis;   // Mise à jour du dernier temps

    sensors_event_t event;            // Structure pour les événements capteurs
    dht.temperature().getEvent(&event); // Lecture de température
    if (!isnan(event.temperature)) {  // Si la valeur est valide
      temp = event.temperature;       // Stocker la température
      Serial.print("Température : ");
      Serial.println(temp);           // Afficher la température
    }

    dht.humidity().getEvent(&event);  // Lecture de l'humidité
    if (!isnan(event.relative_humidity)) {
      hum = event.relative_humidity;  // Stocker l'humidité
      Serial.print("Humidité : ");
      Serial.println(hum);            // Afficher l'humidité
    }

    msgStr = String(temp) + "," + String(hum); // Construire le message
    char msg[msgStr.length() + 1];    // Créer le tableau de caractères
    msgStr.toCharArray(msg, sizeof(msg)); // Convertir String → char[]
    client.publish(topic, msg);       // Publier les données sur le topic MQTT
    Serial.print("Données publiées sur ");
    Serial.print(topic);
    Serial.print(" : ");
    Serial.println(msgStr);           // Afficher ce qui a été envoyé
  }
}












































