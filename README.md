# Installation

### Omgeving aanmaken
als eerste een workspace aanmaken, voor dit voorbeeld gebruiken we de naam warehouse:

```
mkdir warehouse_ws/src/
```

cd erin:

```
cd warehouse_ws/src/
```


### repository clonen

```
git clone https://github.com/MilesSVG/l2.1-lu3-master-robot-sim .
```

# Building

vanuit `warehouse_ws`:


```
source /opt/ros/jazzy/setup.bash
rosdep install --from-paths src --ignore-src -r -y
colcon build
```

in een nieuwe terminal, navigeer naar de workspace:
```
source install/setup.bash
```


# Interfaces
## Messages
### Lock State
Publiceert vanuit de master de huidige sluisstatus.

### Log Event
Logging die door zowel de robots als de master gebruikt kunnen worden.

### Robot Status
Statusupdates die gepubliceerd worden door de robots

## Services
### Execute Task
nog niet geimplementeerd

### Report Completed
Een robot geeft aan bij de master of een taak is voltooid

### Request Transfer
Een robot vraagt aan bij de master om iets af te zetten bij de sluis.


# Logging
nog niet geimplementeerd

# Master

# Robot