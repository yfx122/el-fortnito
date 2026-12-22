#pragma once
#include "../imgui/imgui.h"
class globals_t {
public:
    int ScreenX;
    int ScreenY;

    int ScreenXHALF;
    int ScreenYHALF;

    

    HWND window_handle;

}; inline globals_t globals;




class visuals_t {
public:


    float box_thickness = 2.4f;  
    float box_gap = 8.0f;        

    bool enabled = true;        
    bool box = true;
	bool showdistance = true;
    bool tracer = false;
    bool skeleton = true;
    bool outline = true;        
    bool show_bot = true;       
    bool chinese_hat = false;   

    ImColor boxvis = ImColor(0, 255, 0, 255);         
    ImColor boxinvis = ImColor(255, 0, 0, 255);       
    ImColor skeletonvis = ImColor(0, 255, 0, 255);     
    ImColor skeletoninvis = ImColor(255, 0, 0, 255);   
    
}; inline visuals_t visuals;




namespace Exploits
{
    inline bool AntiAim = false;
    inline float AntiAimSpeed = 20.0f;
}

