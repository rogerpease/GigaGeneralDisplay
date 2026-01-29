// RDP Code to display on my Arduino Giga display screen. 
//
// gatche

#include <Arduino_JSON.h>
#include "Arduino_GigaDisplay_GFX.h"
#include <WiFi.h>
#include "secrets.h"

GigaDisplay_GFX display; // create the object

// RGB565 format 

#define WHITE 0xFFFF
#define BLACK 0x0000
#define BLUE   0x00FF
#define HUH   0x0FF0
#define YELLOW 0xFFE0
#define GREEN (YELLOW|BLUE)
#define LIGHTBLUE 0x5f7f


#define DISPLAY_COLS (40)
#define DISPLAY_LINES (10)


char ssid[] = SECRET_SSID;        // your network SSID (name)
char pass[] = SECRET_PASS;    // your network password (use for WPA, or use as key for WEP)
char server[] = SECRET_SERVER;
int port = SECRET_PORT; 

class DisplayConfig {

  public: 
    DisplayConfig(int bgcolor) { this->cleartext(); this->textbgcolor = bgcolor; }
    DisplayConfig() { this->cleartext(); this->textbgcolor = BLACK; }

    char textlines[DISPLAY_LINES][40];
    int textcolors[DISPLAY_LINES];
    int textbgcolor; 


    void setTextColor(int i,int color) { this->textcolors[i] = color; }
    void setTextColor(int color) { for (int i = 0; i < DISPLAY_LINES; i++) this->textcolors[i] = color; }


    void setLine(int i, const char * text ) {  strcpy(&(this->textlines[i][0]),text); }
  
    void cleartext() { 
         for (int i = 0; i < DISPLAY_LINES; i ++) { this->textlines[i][0] = 0; this->textcolors[i] = WHITE; }
         this->textbgcolor = BLACK; 
    }

};



WiFiClient client;

void setdisplay(DisplayConfig d)
{
  display.setCursor(0, 0);
  display.fillScreen(d.textbgcolor);
  display.setRotation(1);
  display.setTextSize(4);
  for (int i = 0; i < DISPLAY_LINES; i ++) {
    display.setTextColor(d.textcolors[i]); 
    display.println(d.textlines[i]);
  }
}





int status = WL_IDLE_STATUS;


void setup() {
  //Initialize serial and wait for port to open:

  display.begin();
  Serial.begin(9600);
  
  DisplayConfig wifistatus;

  // check for the WiFi module:
  if (WiFi.status() == WL_NO_MODULE) {
      wifistatus.setLine(0,"No Wifi module");
      wifistatus.setTextColor(0,0xFFFF);
      setdisplay(wifistatus);
      return;
  }

  wifistatus.setLine(0,"Connecting Wifi");
  setdisplay(wifistatus);
  

  // attempt to connect to WiFi network:
  while (status != WL_CONNECTED) {
    
    // Connect to WPA/WPA2 network. Change this line if using open network:
    status = WiFi.begin(ssid, pass);

    wifistatus.setLine(0,"Trying to connect to Wifi");
    wifistatus.setLine(1,ssid);
    
    char line[100];
    sprintf(line,"%s:%d",server,port);
    wifistatus.setLine(2,line);
    setdisplay(wifistatus);

    // wait 3 seconds for connection:
    delay(3000);
  }
  wifistatus.cleartext();
  wifistatus.setLine(0,"Connected");
  setdisplay(wifistatus);
  
}

#define CLIENTTEXTBYTES (500)

char clienttext[CLIENTTEXTBYTES]; 
int clientbytes = 0; 

void get_clienttext()
{
  Serial.write("Client_gettext\n");
  memset(clienttext,0,CLIENTTEXTBYTES);

  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  // print your board's IP address:
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);


  int result = client.connect(server,port);
  if (client.connected()) 
  {
    client.write("");
    Serial.write("Client Connected");
    delay(100);
    while (client.available())
    {
      Serial.write("Client available");
      clientbytes = client.readBytes(clienttext,CLIENTTEXTBYTES);
      char clientbytesline[100];
      sprintf(clientbytesline,"%d",clientbytes);
      Serial.write(clientbytesline);
      Serial.write(" bytes written\n");
    }  
    Serial.write("End Receipt\n");
  
    
  }
  else {
    Serial.write("Could not connect error ");
    char errorline[100];
    sprintf(errorline,"%d\n",result);
    Serial.write(errorline);

  }
  client.stop();
}



void loop(){


  int Wifi_connected = (status == WL_CONNECTED);

  DisplayConfig mydisplay;

  memset(clienttext,0,CLIENTTEXTBYTES);      
      
  get_clienttext();
  JSONVar topObject = JSON.parse(clienttext);
    
  mydisplay.textbgcolor = topObject["bgcolor"];
  JSONVar mylines = topObject["linetext"];
  JSONVar mylinecolors = topObject["linecolors"];

  for (int linenum = 0; linenum < mylines.length();linenum ++)
  {
    char line[100];
    const char * stringify =  JSON.stringify(mylines[linenum]).c_str();
    int len = strlen(stringify);
    strcpy(line,&stringify[1]);
    line[len-2] = 0;
    Serial.println(line);
    mydisplay.setLine(linenum, line);
    mydisplay.setTextColor(linenum,mylinecolors[linenum]);
  }
      
     // copy_clienttext_to_display();
  setdisplay(mydisplay);
  delay(900);
   
}