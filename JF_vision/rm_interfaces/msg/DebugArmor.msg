int32 center_x
string type
string number
float32 confidence
int32 area
int32 quarter_turns_ccw
bool accepted

# First failing stage for this classified candidate. Coarse component rejections
# are counted in DebugArmors without creating a message for every noise speck.
uint8 ACCEPTED=0
uint8 NO_CLASSIFIER=1
uint8 CLASSIFIER_REJECTED=2
uint8 LOW_CONFIDENCE=3
uint8 UNLISTED_NUMBER=4
uint8 INVALID_GEOMETRY=5
uint8 ASPECT_TOO_SMALL=6
uint8 ASPECT_TOO_LARGE=7
uint8 FILL_TOO_SMALL=8
uint8 FILL_TOO_LARGE=9
uint8 REGISTRATION_FAILED=10
uint8 rejection_reason
float32 aspect_ratio
float32 fill_ratio
