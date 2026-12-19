
//Please refer to https://github.com/odutra00/Portao
#include "RMaker.h"
#include "WiFi.h"
#include "WiFiProv.h"
#include "AppInsights.h"
#include <thermistor.h>
#include <esp_rmaker_standard_types.h>

// Set Defalt Values
const char *service_name = "Portao";
const char *pop = "Odilon";
// Define a global boolean variable
bool FIRST_CONNECTION = false;
unsigned long currentMillis; //= millis();
unsigned long previousMillis = 0;
unsigned long RECONNECT_INTERVAL = 10000; // Check every 10 seconds

const int PULSE_DURATION = 200;
// GPIO for push button
#if CONFIG_IDF_TARGET_ESP32C3
static int gpio_0 = 9;
static int gpio_switch = 7;
#else
// GPIO for virtual device
static int gpio_0 = 0;
static int gpio_switch_Portao = 16;//pino 25
static int gpio_switch_LEDs = 17;     //pino 27
static int gpio_sensor_Portao = 18; // pino 18
static int gpio_switch_Hall = 19;    // fonte 220V fase/fase: jumpear os 2 reles neste GPIO

#endif

/* Variable for reading pin status*/
bool switch_state_Portao = true; //placas de reles acionados com 0
bool switch_state_LEDs = true; //placas de reles acionados com 0
bool switch_state_Hall = true; //placas de reles acionados com 0
bool sensor_state_Portao = false; // 0: aberto, 1: fechado
bool portao_Interruption_Flag = false;
int sensor_state_Portao_Int = 1;


// The framework provides some standard device types like switch, lightbulb,
// fan, temperaturesensor.
esp_rmaker_device_t *garage_door_Portao; //Customized device
static Switch *switch_LEDs = NULL; //Standard Device
static Switch *switch_Hall = NULL; //Standard Device

void sysProvEvent(arduino_event_t *sys_event)
{
  switch (sys_event->event_id) {
    case ARDUINO_EVENT_PROV_START:
#if CONFIG_IDF_TARGET_ESP32S2
        Serial.printf("\nProvisioning Started with name \"%s\" and PoP \"%s\" on SoftAP\n",
                      service_name, pop);
        printQR(service_name, pop, "softap");
#else
        Serial.printf("\nProvisioning Started with name \"%s\" and PoP \"%s\" on BLE\n",
                      service_name, pop);
        printQR(service_name, pop, "ble");
#endif
        break;
    case ARDUINO_EVENT_PROV_INIT:
        wifi_prov_mgr_disable_auto_stop(10000);
        break;
    case ARDUINO_EVENT_PROV_CRED_SUCCESS:
        wifi_prov_mgr_stop_provisioning();
        break;
    //Try to add feature for forcing reconnecting from time to time
    case SYSTEM_EVENT_STA_GOT_IP:
        FIRST_CONNECTION = true; // Set the boolean to true when connected
        Serial.printf("\nWiFi Connected at added event SYSTEM_EVENT_STA_GOT_IP and FIRST_CONNECTION = %d", FIRST_CONNECTION);
        break;
    case SYSTEM_EVENT_STA_DISCONNECTED:
        // wifiConnected = false; // Set the boolean to false when disconnected
        Serial.println("WiFi Disconnected");
        break;
    default:;
    }
}


// Simula um aperto no botao do portao: pulso de 0 por PULSE_DURATION ms.
// O rele sempre volta para HIGH (desligado), nunca fica preso acionado.
void pulse_Portao() {
    digitalWrite(gpio_switch_Portao, LOW);
    delay(PULSE_DURATION); // Duração do pulso
    digitalWrite(gpio_switch_Portao, HIGH);
}

esp_err_t write_callback_Portao(const esp_rmaker_device_t *device, 
                                const esp_rmaker_param_t *param, 
                                const esp_rmaker_param_val_t val, 
                                void *priv_data, 
                                esp_rmaker_write_ctx_t *ctx) {
    const char *param_name = esp_rmaker_param_get_name(param);
    if (strcmp(param_name, "LockState") == 0) {
        // Atualize o estado do LockState aqui
        printf("Lockstate atualizado para: %d\n", val.val.i);
    } else if (strcmp(param_name, "Power") == 0) {
        // Atualize o estado do Power aqui
        const char *device_name = esp_rmaker_device_get_name(device);
        const char *param_name = esp_rmaker_param_get_name(param);
        if (strcmp(param_name, "Power") == 0)
        {
            Serial.printf("Received value = %s for %s - %s\n", val.val.b ? "true" : "false", device_name, param_name);
            pulse_Portao();
            //esp_rmaker_param_update_and_report(param, val);
            // Voltar ao estado anterior após 200 ms
            //delay(PULSE_DURATION);
            //param_val_t previous_val;
            //previous_val.val.b = !val.val.b;
            //esp_rmaker_param_update_and_report(param, previous_val);
        }
        printf("Power atualizado para: %d\n", val.val.b);
    }
    return ESP_OK;
}



void write_callback_LEDs(Device *device, Param *param, const param_val_t val,
                         void *priv_data, write_ctx_t *ctx)
{
    // Handle changes in the switch_LEDs state here
    // Update GPIO state and report parameter
    const char *device_name = device->getDeviceName();
    const char *param_name = param->getParamName();

    if (strcmp(param_name, "Power") == 0) {
        Serial.printf("Received value = %s for %s - %s\n",
                      val.val.b ? "true" : "false", device_name, param_name);
        switch_state_LEDs = val.val.b;
        (switch_state_LEDs == false) ? digitalWrite(gpio_switch_LEDs, HIGH)
        : digitalWrite(gpio_switch_LEDs, LOW);
        param->updateAndReport(val);
    }
}


void write_callback_Hall(Device *device, Param *param, const param_val_t val,
                         void *priv_data, write_ctx_t *ctx)
{
    const char *device_name = device->getDeviceName();
    const char *param_name = param->getParamName();

    if (strcmp(param_name, "Power") == 0) {
        Serial.printf("Received value = %s for %s - %s\n",
                      val.val.b ? "true" : "false", device_name, param_name);
        switch_state_Hall = val.val.b;
        (switch_state_Hall == false) ? digitalWrite(gpio_switch_Hall, HIGH)
        : digitalWrite(gpio_switch_Hall, LOW);
        param->updateAndReport(val);
    }
}


//////////////////////////////////////////////////////////////////////////SETUP //////////////////////////////////////////////////////////////////

void setup()
{
    Serial.begin(115200);
    pinMode(gpio_0, INPUT);
    digitalWrite(gpio_switch_Portao, switch_state_Portao); // nivel antes do pinMode: evita glitch em LOW no boot
    pinMode(gpio_switch_Portao, OUTPUT);
    digitalWrite(gpio_switch_LEDs, switch_state_LEDs); // nivel antes do pinMode: evita glitch em LOW no boot
    pinMode(gpio_switch_LEDs, OUTPUT);
    digitalWrite(gpio_switch_Hall, switch_state_Hall); // nivel antes do pinMode: evita glitch em LOW no boot
    pinMode(gpio_switch_Hall, OUTPUT);
    pinMode(gpio_sensor_Portao, INPUT);
    attachInterrupt(gpio_sensor_Portao, trataInterrupcaoPortao, CHANGE); // Configura a interrupção para acionar se portao abrir ou fechar

    //if (digitalRead(gpio_sensor_Portao) == HIGH){ //portão aberto
    //always execute interruption routine to set garage door status properly
    portao_Interruption_Flag = true;
    //}


    Node my_node;
    my_node = RMaker.initNode("Portão");


    // Initialize switch devices
    switch_LEDs = new Switch("LEDs", &gpio_switch_LEDs, false);
    switch_Hall = new Switch("Hall", &gpio_switch_Hall, false);
    
    if (!switch_LEDs || !switch_Hall){
        return;
    }

    //Creating Garage Door customized
    garage_door_Portao = esp_rmaker_device_create("Garagem", "esp.device.garage-door", &gpio_switch_Portao);
    // Adding Power param
    esp_rmaker_param_t *parametro_power_Portao = esp_rmaker_param_create("Power", ESP_RMAKER_PARAM_POWER, esp_rmaker_bool(true), PROP_FLAG_READ | PROP_FLAG_WRITE);
    esp_rmaker_param_add_ui_type(parametro_power_Portao, ESP_RMAKER_UI_TRIGGER);//ESP_RMAKER_UI_PUSHBUTTON);
    esp_rmaker_device_add_param(garage_door_Portao, parametro_power_Portao);
    //Adding LockState param
    esp_rmaker_param_t *parametro_sensor_Portao = esp_rmaker_param_create("LockState", NULL, esp_rmaker_str("Fechado"), PROP_FLAG_READ);
    //esp_rmaker_param_add_ui_options(parametro_sensor_Portao, "Fechado", "Aberto", "Travado");
    esp_rmaker_param_add_ui_type(parametro_sensor_Portao, ESP_RMAKER_UI_TEXT);
    esp_rmaker_device_add_param(garage_door_Portao, parametro_sensor_Portao);
    
    // Registering call backs
    esp_rmaker_device_add_cb(garage_door_Portao, write_callback_Portao, NULL);
    switch_LEDs->addCb(write_callback_LEDs);
    switch_Hall->addCb(write_callback_Hall);
    
    // Adding switch device to the node
    esp_rmaker_node_add_device(esp_rmaker_get_node(), garage_door_Portao);
    my_node.addDevice(*switch_LEDs);
    my_node.addDevice(*switch_Hall);
            
    // This is optional
    RMaker.enableOTA(OTA_USING_TOPICS);
    // If you want to enable scheduling, set time zone for your region using
    // setTimeZone(). The list of available values are provided here
    // https://rainmaker.espressif.com/docs/time-service.html
    RMaker.setTimeZone("America/Sao_Paulo");
    //  Alternatively, enable the Timezone service and let the phone apps set the
    //  appropriate timezone
    RMaker.enableTZService();

    RMaker.enableSchedule();

    RMaker.enableScenes();
    // Enable ESP Insights. Insteads of using the default http transport, this function will
    // reuse the existing MQTT connection of Rainmaker, thereby saving memory space.
    initAppInsights();

    RMaker.enableSystemService(SYSTEM_SERV_FLAGS_ALL, 2, 2, 2);

    RMaker.start();

    WiFi.onEvent(sysProvEvent);
#if CONFIG_IDF_TARGET_ESP32S2
    WiFiProv.beginProvision(WIFI_PROV_SCHEME_SOFTAP, WIFI_PROV_SCHEME_HANDLER_NONE,
                            WIFI_PROV_SECURITY_1, pop, service_name);
#else
    WiFiProv.beginProvision(WIFI_PROV_SCHEME_BLE, WIFI_PROV_SCHEME_HANDLER_FREE_BTDM,
                            WIFI_PROV_SECURITY_1, pop, service_name);
#endif
}

void loop()
{
  if (digitalRead(gpio_0) == LOW) {  // Push button pressed
      // Key debounce handling
      delay(100);
      int startTime = millis();
      while (digitalRead(gpio_0) == LOW) {
          delay(50);
      }
      int endTime = millis();

      if ((endTime - startTime) > 10000) {
          // If key pressed for more than 10secs, reset all
          Serial.printf("Reset to factory.\n");
          RMakerFactoryReset(2);
      } else if ((endTime - startTime) > 3000) {
          Serial.printf("Reset Wi-Fi.\n");
          // If key pressed for more than 3secs, but less than 10, reset Wi-Fi
          RMakerWiFiReset(2);
      } else {
          // Toque curto: aciona o portao com o mesmo pulso usado pelo app.
          // (O exemplo original alternava o rele e o deixava preso acionado.)
          Serial.printf("Botao local: pulso no portao.\n");
          pulse_Portao();
      }
  }


  //To activate update of garage door status.
  if (portao_Interruption_Flag){
    portao_Interruption_Flag = false;
    if (digitalRead(gpio_sensor_Portao) == HIGH){ //portao aberto
      // Toggle device state
      sensor_state_Portao_Int = 0; //0=aberto, 1=aberto, 2=jammed
      //FLAG_TRIGGER_BOMBINHA_OFF = false;
      Serial.printf("Portão aberto - %s.\n", sensor_state_Portao ? "true" : "false");
      //garage_door_Portao.updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, sensor_state_Portao_Int);
      update_lockstate(sensor_state_Portao_Int);

    }
    else{ 
      sensor_state_Portao_Int = 1; //0=aberto, 1=aberto, 2=jammed
      //FLAG_TRIGGER_BOMBINHA_OFF = false;
      Serial.printf("Portão fechado - %s.\n", sensor_state_Portao ? "true" : "false");
      //garage_door_Portao.updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, sensor_state_Portao_Int);
      update_lockstate(sensor_state_Portao_Int);  
    }
  }


  //logic to force reconnection
  currentMillis = millis();
  if ( FIRST_CONNECTION && (WiFi.status() != WL_CONNECTED) && (currentMillis - previousMillis >= RECONNECT_INTERVAL)) {
    Serial.printf("\nGot in Recconection control loop. %dFIRST_CONNECTION =  and %dWL_CONNECTED = ", FIRST_CONNECTION,  WL_CONNECTED);
    Serial.println("Wi-Fi connection lost. Timeout over. Reconnecting...");
    WiFi.disconnect();
    WiFi.reconnect();
    // reconnecting = true;
    // Subsequent reconnection attempts
    previousMillis = currentMillis;
  }
  delay(100);
}

void trataInterrupcaoPortao(){
  portao_Interruption_Flag = true;
}

// Função onde você quer atualizar o LockState
void update_lockstate(int new_state) {
    char* state_str;
    if (new_state == 1) state_str = "Fechado";
    else if (new_state == 0) state_str = "Aberto";
    else state_str = "Travado";

    esp_rmaker_param_t *lockstate_param = esp_rmaker_device_get_param_by_name(garage_door_Portao, "LockState");
    if (lockstate_param) {
        //esp_rmaker_param_update_and_report(lockstate_param, esp_rmaker_int(new_state));
        esp_rmaker_param_update_and_report(lockstate_param, esp_rmaker_str(state_str));
    }
}

void update_power(bool new_state) {
    esp_rmaker_param_t *power_param = esp_rmaker_device_get_param_by_name(garage_door_Portao, "Power");
    if (power_param) {
        esp_rmaker_param_update_and_report(power_param, esp_rmaker_bool(new_state));
    }
}

