String buildPSUTelemetryPackage(){
  gson::string gs;
  gs.beginObj();
    gs.beginObj("PSU");
      gs["Uop"] = (uint16_t)psu.actOutVoltage;
      gs["Iop"] = (uint16_t)psu.actCurrent;
      gs["Pop"] = (uint16_t)psu.actPower;
      gs["Uip"] = (uint16_t)psu.actInVoltage;
      gs["Wh"] = (uint16_t)(psu.actOutEnergy-zeroEnergy+correctionEnergy);
    gs.endObj();
  gs.endObj();
  gs.end();
  Serial.println(gs);
  return String(gs);
}

String buildGPSTelemetryPackage(){
  gson::string gs;
  gs.beginObj();
    gs.beginObj("GPS");
      gs["Lat"] = lat2*10000;
      gs["Lon"] = lon2*10000;
      gs["Spd"] = speed2;
      gs["Sat"] = vsat2;
    gs.endObj();
  gs.endObj();
  gs.end();
  Serial.println(gs);
  return String(gs);
}

String buildAccelTelemetryPackage(){
  gson::string gs;
  gs.beginObj();
    gs.beginObj("Accel");
      gs["X"] = (int16_t)(accel_x*100);
      gs["Y"] = (int16_t)(accel_y*100);
      gs["Z"] = (int16_t)(accel_z*100);
    gs.endObj();
  gs.endObj();
  gs.end();
  Serial.println(gs);
  return String(gs);
}

String buildFullTelemetryPackage(){
  gson::string gs;
  gs.beginObj();
    gs["ID"] = CAR_ID;
    gs["RSSI"] = rssi;
    if(isAccelReady){
      gs.beginObj("Accel");
        gs["X"] = (int16_t)(accel_x*100);
        gs["Y"] = (int16_t)(accel_y*100);
        gs["Z"] = (int16_t)(accel_z*100);
      gs.endObj();
    }

    if(areGPSDataValid){
      gs.beginObj("GPS");
        gs["Lat"] = (uint32_t)(lat2*10000);
        gs["Lon"] = (uint32_t)(lon2*10000);
        gs["Spd"] = speed2;
        gs["Sat"] = vsat2;
      gs.endObj();
    }

    if(psu.areDataValid){
      gs.beginObj("PSU");
        gs["Uop"] = (uint16_t)psu.actOutVoltage;
        gs["Iop"] = (uint16_t)psu.actCurrent;
        gs["Pop"] = (uint16_t)psu.actPower;
        gs["Uip"] = (uint16_t)psu.actInVoltage;
        gs["Wh"] = (uint16_t)(psu.actOutEnergy);
      gs.endObj();
    }

    gs.beginObj("SYS");
        gs["Vbat"] = (uint16_t)VBat;
        gs["DC"] = (uint16_t)isDCConnected;
        gs["Err"] = (uint32_t)error_code;
    gs.endObj();
  gs.endObj();
  gs.end();
  Serial.println(gs);

  error_code = 0;

  return String(gs);
}

void parsePSUInputData(String data){
  gson::Parser p;
  p.parse(data);
  if(p["ID"] == CAR_ID || p["ID"] == 0){
    if(p["PSU"].has("U")){
      setVoltage((uint16_t)p["PSU"]["U"]);
    }
    if(p["PSU"].has("I")){
      setCurrent((uint16_t)p["PSU"]["I"]);
    }
    if(p["PSU"].has("St")){
      setState((bool)int(p["PSU"]["St"]));
    }
  }
}
