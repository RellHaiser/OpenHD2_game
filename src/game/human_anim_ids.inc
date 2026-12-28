// The numbers of the animations, once for the code (human_anim_ids.h: HUMAN_ANIM_STAND) and for the names of
// Tables\OpenHD2\animations.toml ("stand"; anim_table.cpp and tools/tables/convert_animations.py).
//
// ANIM_ID(list, name, number). The numbers are places in Tables\anim.sav and dog_anim.sav, are sent to the other machines and
// written to saved games, and the code goes by their ranges: they stay as they are. A number that is not here has no use that
// is known; the file calls it by its hexadecimal number ("unknown_1d").

// --- Of the body: E_HumanAnim, each for the three stances -------------------------------------------
ANIM_ID(HUMAN_ANIM, DOOR_OPEN_1, 0x00)                  // from one side of the door ("dvere")
ANIM_ID(HUMAN_ANIM, DOOR_OPEN_2, 0x01)                  // and from the other
ANIM_ID(HUMAN_ANIM, DOOR_CLOSE_1, 0x02)
ANIM_ID(HUMAN_ANIM, DOOR_CLOSE_2, 0x03)
ANIM_ID(HUMAN_ANIM, MANIPULATE, 0x04)                   // "manipul"
ANIM_ID(HUMAN_ANIM, MANIPULATE_LONG, 0x05)              // "manipulm"
ANIM_ID(HUMAN_ANIM, TIE_UP, 0x06)                       // "svazuje1"
ANIM_ID(HUMAN_ANIM, BE_TIED_UP, 0x07)                   // "svazovanej"
// The climbing moves led by the head dummy, 0x08 to 0x0E: onto a ladder from its top, over obstacles by their height, off a
// ladder over its top.
ANIM_ID(HUMAN_ANIM, LADDER_TOP_ENTER, 0x08)             // "slezZEBda"
ANIM_ID(HUMAN_ANIM, STEP_UP_LOW, 0x09)                  // "nakroc4a" (never chosen)
ANIM_ID(HUMAN_ANIM, STEP_UP, 0x0A)                      // "nakrocV6a"
ANIM_ID(HUMAN_ANIM, CLIMB_LOW, 0x0B)                    // "stPREKca"
ANIM_ID(HUMAN_ANIM, CLIMB_MEDIUM, 0x0C)                 // "vPREKha"
ANIM_ID(HUMAN_ANIM, CLIMB_HIGH, 0x0D)                   // "vys_prek2a"
ANIM_ID(HUMAN_ANIM, LADDER_TOP_LEAVE, 0x0E)             // "zZEBda"
ANIM_ID(HUMAN_ANIM, FALLING, 0x11)                      // "vPAD01"
ANIM_ID(HUMAN_ANIM, JUMP, 0x12)                         // asked for: one of the two others by the stance (no file)
ANIM_ID(HUMAN_ANIM, LAND_HIGH, 0x14)                    // "doskKLa" (standing, from high up)
ANIM_ID(HUMAN_ANIM, LAND_CROUCHED, 0x15)                // "doskKLa"
ANIM_ID(HUMAN_ANIM, LAND_LOW, 0x16)                     // "doskSTb"
ANIM_ID(HUMAN_ANIM, JUMP_CROUCHED, 0x17)                // "skokDRc"
ANIM_ID(HUMAN_ANIM, JUMP_STANDING, 0x18)                // "jump"
ANIM_ID(HUMAN_ANIM, HEAL, 0x19)                         // "medik01"
ANIM_ID(HUMAN_ANIM, STAND_TO_CROUCH, 0x1A)              // "st-dr3"
ANIM_ID(HUMAN_ANIM, CROUCH_TO_STAND, 0x1B)              // "dr-st3"
ANIM_ID(HUMAN_ANIM, SIT_DOWN, 0x1C)                     // "sednuti"
ANIM_ID(HUMAN_ANIM, STAND_UP, 0x1D)                     // "zeseduR"
ANIM_ID(HUMAN_ANIM, CROUCH_TO_LIE, 0x1E)                // "dr-leR"
ANIM_ID(HUMAN_ANIM, LIE_TO_CROUCH, 0x1F)                // "le-drR"
ANIM_ID(HUMAN_ANIM, STAND_TO_LIE, 0x20)                 // "st-leR"
ANIM_ID(HUMAN_ANIM, LIE_TO_STAND, 0x21)                 // "le-st3"
ANIM_ID(HUMAN_ANIM, SITTING, 0x22)                      // "sedim1"
ANIM_ID(HUMAN_ANIM, SITTING_CROSS_LEGGED, 0x23)         // "sedimturek"
ANIM_ID(HUMAN_ANIM, SIT_DOWN_CROSS_LEGGED, 0x24)        // "sedamturek"
ANIM_ID(HUMAN_ANIM, STAND_UP_CROSS_LEGGED, 0x25)        // "vstavamtur"
ANIM_ID(HUMAN_ANIM, STAND_UP_FAST, 0x26)                // "zeseduR", with a quicker blend
ANIM_ID(HUMAN_ANIM, CUT_WIRE, 0x27)                     // "strihaLOOP"
ANIM_ID(HUMAN_ANIM, INTERACT_24, 0x28)                  // of that interaction (no file)
// Standing, crouching or lying in place: 0x29 to 0x41, and of these 0x2D to 0x36 standing, 0x37 to 0x3E crouching and 0x3F to
// 0x41 lying. The arrivals follow a change of stance, the fidgets come after a time.
ANIM_ID(HUMAN_ANIM, TURN_RIGHT, 0x2B)                   // "otocP"
ANIM_ID(HUMAN_ANIM, TURN_LEFT, 0x2C)                    // "otocL"
ANIM_ID(HUMAN_ANIM, STAND, 0x2D)                        // "static02NEW"
ANIM_ID(HUMAN_ANIM, STAND_ARRIVED, 0x2E)
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_1, 0x2F)               // "stani01"
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_2, 0x30)
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_3, 0x31)
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_4, 0x32)
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_5, 0x33)
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_6, 0x34)
ANIM_ID(HUMAN_ANIM, STAND_FIDGET_7, 0x35)
ANIM_ID(HUMAN_ANIM, STAND_READY, 0x36)                  // the weapon is up ("staticZB")
ANIM_ID(HUMAN_ANIM, CROUCH, 0x37)                       // "drep1"
ANIM_ID(HUMAN_ANIM, CROUCH_ARRIVED, 0x38)
ANIM_ID(HUMAN_ANIM, CROUCH_FIDGET_1, 0x39)
ANIM_ID(HUMAN_ANIM, CROUCH_FIDGET_2, 0x3A)
ANIM_ID(HUMAN_ANIM, CROUCH_FIDGET_3, 0x3B)
ANIM_ID(HUMAN_ANIM, CROUCH_FIDGET_4, 0x3C)
ANIM_ID(HUMAN_ANIM, CROUCH_FIDGET_5, 0x3D)
ANIM_ID(HUMAN_ANIM, CROUCH_READY, 0x3E)                 // "drepZB1"
ANIM_ID(HUMAN_ANIM, LIE, 0x3F)                          // "leh1b1"
ANIM_ID(HUMAN_ANIM, LIE_ARRIVED, 0x40)                  // "leziN"
ANIM_ID(HUMAN_ANIM, LIE_READY, 0x41)                    // "lehZB"
ANIM_ID(HUMAN_ANIM, MANIPULATE_UNDER_WATER, 0x59)       // "potapManipul"
ANIM_ID(HUMAN_ANIM, SWIM, 0x5A)                         // "plavani3"
ANIM_ID(HUMAN_ANIM, SWIM_STILL, 0x5B)                   // "plavST"
ANIM_ID(HUMAN_ANIM, DIVE, 0x5C)                         // with diving gear ("potapec")
ANIM_ID(HUMAN_ANIM, DIVE_STILL, 0x5D)                   // "potapecM"
ANIM_ID(HUMAN_ANIM, PICK_UP_BODY, 0x5E)                 // "uchprestoj4"
ANIM_ID(HUMAN_ANIM, PUT_DOWN_BODY, 0x5F)                // "upuprestoj4"
ANIM_ID(HUMAN_ANIM, BODY_CARRIED, 0x60)                 // the carried body's own ("mrtvolak1")
ANIM_ID(HUMAN_ANIM, BODY_PUT_DOWN, 0x61)                // "mrtvolaP1"
ANIM_ID(HUMAN_ANIM, TIED_UP, 0x62)                      // "svazanej"
ANIM_ID(HUMAN_ANIM, LOCK_DOOR, 0x67)                    // or unlocks it ("odemceST")
ANIM_ID(HUMAN_ANIM, LADDER_UP, 0x6A)                    // "LEZUP2da"
ANIM_ID(HUMAN_ANIM, LADDER_DOWN, 0x6B)                  // "LEZDWN1da"
ANIM_ID(HUMAN_ANIM, LADDER_SLIDE, 0x6C)                 // "rychleZEBD"
ANIM_ID(HUMAN_ANIM, IN_SUBMARINE, 0x6F)                 // "naponorce"
// The deaths: 0x71 to 0x9A.
ANIM_ID(HUMAN_ANIM, DEATH_TIED_UP, 0x71)                // "svazSMRT"
ANIM_ID(HUMAN_ANIM, DEATH_ASTRIDE_1, 0x72)              // on a motorbike or the submarine ("smrtMOT1")
ANIM_ID(HUMAN_ANIM, DEATH_ASTRIDE_2, 0x73)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_BLAST, 0x74)         // "dthBAZs"
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_BLAST, 0x75)
ANIM_ID(HUMAN_ANIM, DEATH_LYING_BLAST, 0x76)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_FORWARD_1, 0x77)     // falls to the front: hit from behind ("death13")
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_FORWARD_2, 0x78)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_FORWARD_3, 0x79)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_FORWARD_4, 0x7A)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_FORWARD_5, 0x7B)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_BACKWARD_1, 0x7C)    // "smrtB1a"
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_BACKWARD_2, 0x7D)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_BACKWARD_3, 0x7E)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_BACKWARD_4, 0x7F)
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_IN_PLACE, 0x80)      // no room to fall ("smrtM2b")
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_LEFT, 0x81)          // "smrtL1c"
ANIM_ID(HUMAN_ANIM, DEATH_STANDING_RIGHT, 0x82)         // "smrtP2a"
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_FORWARD_1, 0x83)
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_FORWARD_2, 0x84)
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_FORWARD_3, 0x85)
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_FORWARD_4, 0x86)
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_BACKWARD_1, 0x87)   // "dthkB4"
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_BACKWARD_2, 0x88)
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_BACKWARD_3, 0x89)
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_IN_PLACE, 0x8A)     // "dthkZ1"
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_LEFT, 0x8B)         // "dthkL5"
ANIM_ID(HUMAN_ANIM, DEATH_CROUCHING_RIGHT, 0x8C)        // "dthkR1"
ANIM_ID(HUMAN_ANIM, DEATH_LYING_1, 0x8D)                // "deathleh1"
ANIM_ID(HUMAN_ANIM, DEATH_LYING_2, 0x8E)
ANIM_ID(HUMAN_ANIM, DEATH_LYING_3, 0x8F)
ANIM_ID(HUMAN_ANIM, DEATH_LYING_4, 0x90)
ANIM_ID(HUMAN_ANIM, DEATH_LYING_5, 0x91)
ANIM_ID(HUMAN_ANIM, DEATH_SITTING_1, 0x92)              // "smrtsed1"
ANIM_ID(HUMAN_ANIM, DEATH_SITTING_2, 0x93)
ANIM_ID(HUMAN_ANIM, DEATH_CROSS_LEGGED, 0x94)           // "smrttur2"
ANIM_ID(HUMAN_ANIM, DEATH_IN_CAR_1, 0x95)               // "smrtauto1"
ANIM_ID(HUMAN_ANIM, DEATH_IN_CAR_2, 0x96)
ANIM_ID(HUMAN_ANIM, DEATH_IN_CAR_3, 0x97)
ANIM_ID(HUMAN_ANIM, DEATH_BACKSTAB, 0x98)               // "smrtpodrez"
ANIM_ID(HUMAN_ANIM, DEATH_BACKSTAB_CROUCHING, 0x99)
ANIM_ID(HUMAN_ANIM, DEATH_DROWNED, 0x9A)                // "utopenec"
ANIM_ID(HUMAN_ANIM, ON_MOTORBIKE, 0x9B)                 // "namotorce"
ANIM_ID(HUMAN_ANIM, PICK_UP_OBJECT, 0x9C)
ANIM_ID(HUMAN_ANIM, PUT_DOWN_OBJECT, 0x9D)
ANIM_ID(HUMAN_ANIM, DRIVER, 0x9E)                       // "ridic"
ANIM_ID(HUMAN_ANIM, PASSENGER, 0x9F)                    // "spol"
ANIM_ID(HUMAN_ANIM, PICK_UP_OBJECT_ONE_HAND, 0xA0)
ANIM_ID(HUMAN_ANIM, PUT_DOWN_OBJECT_ONE_HAND, 0xA1)
ANIM_ID(HUMAN_ANIM, LEAN_LEFT, 0xA2)                    // "vykouk_L1b"
ANIM_ID(HUMAN_ANIM, LEAN_RIGHT, 0xA3)                   // "vykouk_P1b"
ANIM_ID(HUMAN_ANIM, LEAN_LEFT_READY, 0xA4)              // "vykouk_LZB"
ANIM_ID(HUMAN_ANIM, LEAN_RIGHT_READY, 0xA5)             // "vykouk_PZB"
// The ways, 0xBE to 0xCD: each also for the six paces.
ANIM_ID(HUMAN_ANIM, MOVE_FORWARD, 0xBE)
ANIM_ID(HUMAN_ANIM, MOVE_BACK, 0xBF)
ANIM_ID(HUMAN_ANIM, MOVE_LEFT, 0xC0)
ANIM_ID(HUMAN_ANIM, MOVE_RIGHT, 0xC1)
ANIM_ID(HUMAN_ANIM, MOVE_FORWARD_LEFT, 0xC2)
ANIM_ID(HUMAN_ANIM, MOVE_FORWARD_RIGHT, 0xC3)
ANIM_ID(HUMAN_ANIM, MOVE_BACK_LEFT, 0xC4)
ANIM_ID(HUMAN_ANIM, MOVE_BACK_RIGHT, 0xC5)
ANIM_ID(HUMAN_ANIM, MOVE_FORWARD_READY, 0xC6)           // with the weapon up
ANIM_ID(HUMAN_ANIM, MOVE_BACK_READY, 0xC7)
ANIM_ID(HUMAN_ANIM, MOVE_LEFT_READY, 0xC8)
ANIM_ID(HUMAN_ANIM, MOVE_RIGHT_READY, 0xC9)
ANIM_ID(HUMAN_ANIM, MOVE_FORWARD_LEFT_READY, 0xCA)
ANIM_ID(HUMAN_ANIM, MOVE_FORWARD_RIGHT_READY, 0xCB)
ANIM_ID(HUMAN_ANIM, MOVE_BACK_LEFT_READY, 0xCC)
ANIM_ID(HUMAN_ANIM, MOVE_BACK_RIGHT_READY, 0xCD)

// --- Of the arms with what they hold: by the way it is carried and the stance ------------------------
ANIM_ID(CARRY_ANIM, HOLD_PLAYER, 0x1E)                  // the players' soldiers
ANIM_ID(CARRY_ANIM, HOLD, 0x1F)                         // the others
ANIM_ID(CARRY_ANIM, READY, 0x20)                        // the weapon is up
ANIM_ID(CARRY_ANIM, PUT_AWAY, 0x22)
ANIM_ID(CARRY_ANIM, DRAW, 0x23)                         // when a mission's script asks for it
ANIM_ID(CARRY_ANIM, DRAW_FAST, 0x24)
ANIM_ID(CARRY_ANIM, STRIKE, 0x25)                       // with the butt ("pazbauder")
ANIM_ID(CARRY_ANIM, FIRE, 0x27)
ANIM_ID(CARRY_ANIM, STAB, 0x46)                         // "bodnuti"
ANIM_ID(CARRY_ANIM, BACKSTAB, 0x47)                     // "podrezSTa"
ANIM_ID(CARRY_ANIM, THROW, 0x4C)
ANIM_ID(CARRY_ANIM, THROW_LOW, 0x4D)                    // underarm
ANIM_ID(CARRY_ANIM, THROW_BELT, 0x4F)                   // a grenade from the belt, with the weapon in the other hand
ANIM_ID(CARRY_ANIM, RELOAD_1, 0x50)
ANIM_ID(CARRY_ANIM, RELOAD_2, 0x51)                     // rockets and shells
ANIM_ID(CARRY_ANIM, RELOAD_3, 0x52)                     // (never chosen)
ANIM_ID(CARRY_ANIM, CARRY_OBJECT, 0x57)                 // "nesST01"
ANIM_ID(CARRY_ANIM, CARRY_BODY, 0x58)                   // "nestmrtv"
ANIM_ID(CARRY_ANIM, THROW_BELT_LOW, 0x5A)

// --- Activities, over the others: the stances again -------------------------------------------------
ANIM_ID(ACTIVITY, SIGN_FOLLOW, 0x00)                    // the squad's orders ("signFO")
ANIM_ID(ACTIVITY, SIGN_STOP, 0x01)
ANIM_ID(ACTIVITY, SIGN_ADVANCE, 0x02)
ANIM_ID(ACTIVITY, SIGN_HOLD_POSITION, 0x03)
ANIM_ID(ACTIVITY, SIGN_TAKE_COVER, 0x04)
ANIM_ID(ACTIVITY, SIGN_WAIT_FOR_SIGNAL, 0x05)           // "signWFMS"
ANIM_ID(ACTIVITY, SIGN_HOLD_FIRE, 0x06)
ANIM_ID(ACTIVITY, SIGN_FIRE_AT_WILL, 0x07)
ANIM_ID(ACTIVITY, LIGHT_CIGARETTE, 0x11)                // "koureniB"
ANIM_ID(ACTIVITY, SMOKE, 0x12)                          // "koureni5"
ANIM_ID(ACTIVITY, INVESTIGATE, 0x15)                    // "manipul1"
ANIM_ID(ACTIVITY, HANDLE_OBJECT, 0x16)                  // "manip01"
ANIM_ID(ACTIVITY, BINOCULARS_OUT, 0x17)                 // "dlkhld5"
ANIM_ID(ACTIVITY, BINOCULARS_AWAY, 0x18)
ANIM_ID(ACTIVITY, HOLD_CARDS, 0x19)                     // "drzkartu"
ANIM_ID(ACTIVITY, PLAY_CARD, 0x1A)                      // "hrejkarty"
ANIM_ID(ACTIVITY, DICE, 0x1B)
ANIM_ID(ACTIVITY, DRINK_FROM_FLASK, 0x1C)               // "pitiFL"
ANIM_ID(ACTIVITY, DRINK, 0x1D)                          // what a script's command names ("pitznec3")
// The reactions to hits: 0x1E to 0x33. (Those that end in _2 are never chosen, and anim.sav has no files for them.)
ANIM_ID(ACTIVITY, HIT_HEAD_FRONT, 0x1E)                 // "zhlava4"
ANIM_ID(ACTIVITY, HIT_HEAD_BEHIND, 0x1F)
ANIM_ID(ACTIVITY, HIT_LEFT_ARM_FRONT, 0x20)
ANIM_ID(ACTIVITY, HIT_LEFT_ARM_FRONT_2, 0x21)
ANIM_ID(ACTIVITY, HIT_LEFT_ARM_BEHIND, 0x22)
ANIM_ID(ACTIVITY, HIT_LEFT_ARM_BEHIND_2, 0x23)
ANIM_ID(ACTIVITY, HIT_RIGHT_ARM_FRONT, 0x24)
ANIM_ID(ACTIVITY, HIT_RIGHT_ARM_FRONT_2, 0x25)
ANIM_ID(ACTIVITY, HIT_RIGHT_ARM_BEHIND, 0x26)
ANIM_ID(ACTIVITY, HIT_RIGHT_ARM_BEHIND_2, 0x27)
ANIM_ID(ACTIVITY, HIT_LEFT_LEG_FRONT, 0x28)
ANIM_ID(ACTIVITY, HIT_LEFT_LEG_FRONT_2, 0x29)
ANIM_ID(ACTIVITY, HIT_LEFT_LEG_BEHIND, 0x2A)
ANIM_ID(ACTIVITY, HIT_LEFT_LEG_BEHIND_2, 0x2B)
ANIM_ID(ACTIVITY, HIT_RIGHT_LEG_FRONT, 0x2C)
ANIM_ID(ACTIVITY, HIT_RIGHT_LEG_FRONT_2, 0x2D)
ANIM_ID(ACTIVITY, HIT_RIGHT_LEG_BEHIND, 0x2E)
ANIM_ID(ACTIVITY, HIT_RIGHT_LEG_BEHIND_2, 0x2F)
ANIM_ID(ACTIVITY, HIT_BODY_FRONT, 0x30)
ANIM_ID(ACTIVITY, HIT_BODY_BEHIND, 0x31)
ANIM_ID(ACTIVITY, HIT_BODY_LEFT, 0x32)
ANIM_ID(ACTIVITY, HIT_BODY_RIGHT, 0x33)
ANIM_ID(ACTIVITY, HANDS_UP, 0x34)                       // "zajatecST"
ANIM_ID(ACTIVITY, COLD, 0x35)
ANIM_ID(ACTIVITY, HOT, 0x36)                            // "teplous"
ANIM_ID(ACTIVITY, CHECK_WEAPON, 0x37)
ANIM_ID(ACTIVITY, HAT, 0x38)
ANIM_ID(ACTIVITY, SHOES, 0x39)
ANIM_ID(ACTIVITY, SALUTE, 0x3A)
ANIM_ID(ACTIVITY, SALUTE_1, 0x3B)                       // "salutovani"
ANIM_ID(ACTIVITY, SALUTE_2, 0x3C)                       // "hailovani"
ANIM_ID(ACTIVITY, BINOCULARS_END, 0x3D)
ANIM_ID(ACTIVITY, POINT, 0x3E)                          // "ukazovani"
ANIM_ID(ACTIVITY, BINOCULARS, 0x41)                     // "dalekohled"
ANIM_ID(ACTIVITY, DROWNING, 0x42)                       // "vpad2"; the scripts' command to eat has it too
ANIM_ID(ACTIVITY, PHONE, 0x43)
ANIM_ID(ACTIVITY, TELEGRAPH, 0x44)
ANIM_ID(ACTIVITY, READ, 0x45)
ANIM_ID(ACTIVITY, CONTROLS, 0x46)                       // hands on the controls ("ridicRUCE")
ANIM_ID(ACTIVITY, SEAT_WEAPON, 0x47)                    // at a seat weapon without a pose
ANIM_ID(ACTIVITY, PHOTO, 0x49)                          // "foti"
ANIM_ID(ACTIVITY, FIRE_FROM_COVER, 0x4A)                // "specStrel"

// --- Dogs --------------------------------------------------------------------------------------------
ANIM_ID(DOG_ANIM, LIMP_BACK, 0x00)
ANIM_ID(DOG_ANIM, LIMP, 0x01)                           // "kriplchuze1"
ANIM_ID(DOG_ANIM, BACK, 0x02)                           // "pescouvani"
ANIM_ID(DOG_ANIM, WALK, 0x03)                           // "peschuze"
ANIM_ID(DOG_ANIM, RUN, 0x04)                            // "pesbeh"
ANIM_ID(DOG_ANIM, ATTACK, 0x05)                         // "pesutok"
ANIM_ID(DOG_ANIM, ATTACK_NEAR, 0x06)                    // "pesutok2"
ANIM_ID(DOG_ANIM, LIE, 0x07)                            // "peslehstatic2"
ANIM_ID(DOG_ANIM, LIE_2, 0x08)
ANIM_ID(DOG_ANIM, STAND, 0x09)                          // "pesstatic"
ANIM_ID(DOG_ANIM, DEATH_LYING_1, 0x0D)                  // "pessmrtleh"
ANIM_ID(DOG_ANIM, DEATH_LYING_2, 0x0E)
ANIM_ID(DOG_ANIM, DEATH_1, 0x0F)                        // "pessmrt1"
ANIM_ID(DOG_ANIM, DEATH_2, 0x10)
ANIM_ID(DOG_ANIM, DEATH_3, 0x11)
ANIM_ID(DOG_ANIM, BARK, 0x12)                           // "pesstekot2a"
ANIM_ID(DOG_ANIM, HIT_LYING, 0x13)
ANIM_ID(DOG_ANIM, HIT, 0x14)                            // "zraneni2"
ANIM_ID(DOG_ANIM, LIE_DOWN, 0x15)                       // "peslehni2"
ANIM_ID(DOG_ANIM, GET_UP, 0x16)                         // "pesvstanleh"
