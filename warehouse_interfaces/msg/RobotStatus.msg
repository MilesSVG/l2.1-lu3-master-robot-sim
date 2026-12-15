# Mogelijke robotstatussen
uint8 IDLE=0
uint8 WAITING=1
uint8 EXECUTING_TASK=2
uint8 ERROR=3
uint8 OFFLINE=4

# Identificatie
string robot_id
string zone

# Actuele toestand
uint8 state

# Huidige opdracht
string task_id
string transfer_id

# Extra informatie
string message