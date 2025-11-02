# VW Passat B8 centre console analogue clock [STM32G431KB]
What is the best clock brand? LIN&Clock :slightly_smiling_face: The part number is [3G0919204C](https://allegro.pl/listing?string=3G0919204C). The code also works for [4H0919204Q](https://allegro.pl/listing?string=4H0919204Q) (Audi A8, 2014).

![VW Passat B8 analogue clock in action](/Assets/Images/vw_passat_b8_clock_in_action.jpg)

# Missing files?
Don't worry :slightly_smiling_face: Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32G4xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# Pinout

| VW B8       | Audi A8       | Signal  |
|:-----------:|:-------------:|:-------:|
| Brown       | Brown         | GND     |
| Violet&blue | Violet&yellow | LIN bus |
| Red&yellow  | Red&violet    | 12 V    |

![VW Passat B8 analogue clock wiring](/Assets/Images/vw_passat_b8_clock_wiring.jpg)
![Audi A8 analogue clock wiring](/Assets/Images/audi_a8_clock_wiring.jpg)

# Scanners
* [LIN bus RX scanner](https://github.com/ufnalski/lin_bus_rx_scanner_g431kb)
* [LIN bus TX scanner](https://github.com/ufnalski/lin_bus_tx_scanner_g431kb)

# Call for action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2025_dzien_popularyzacji_matematyki/Dzien_Popularyzacji_Matematyki_2025.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them!

> [!WARNING]
> LIN&Clock - do try this at home :exclamation:

200+ challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned :sunglasses:
