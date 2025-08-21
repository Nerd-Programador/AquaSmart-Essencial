/*
#ifndef FIREBASEMANAGER_H
#define FIREBASEMANAGER_H

#include <Firebase.h>
#include "Config.h"
#include "RelayControl.h"
#include "TempSensor.h"

class FirebaseManager {
public:
    FirebaseManager();
    void begin();
    void handle();
    // A declaração da função agora está aqui, corretamente.
    void sendStatus(float temp, bool heaterState, bool lumenState);
    bool isReady();

private:
    FirebaseData _fbdo;
    FirebaseAuth _auth;
    FirebaseConfig _config;

    bool _isReady = false;
    unsigned long _previousStatusMillis = 0;
    String _uid;
};

#endif // FIREBASEMANAGER_H

*/