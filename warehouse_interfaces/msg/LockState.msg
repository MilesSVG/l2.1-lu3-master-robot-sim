# Mogelijke sluisstatussen
uint8 FREE=0
uint8 RESERVED_FOR_DROP=1
uint8 OCCUPIED_FOR_PICKUP=2
uint8 RESERVED_FOR_PICKUP=3

# Actuele status
uint8 state

# Robot die momenteel toegang heeft
string reserved_by

# Bijbehorende overdracht
string transfer_id

# Zone waarvoor het object bestemd is
string destination_zone