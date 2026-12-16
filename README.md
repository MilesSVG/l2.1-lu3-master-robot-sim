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


# interfaces
# master
# logging
# robot
