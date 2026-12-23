/*
 *  Copyright (C) SplinterGU (Fenix/BennuGD) (Since 2006)
 *  Copyright (C) 2002-2006 Fenix Team (Fenix)
 *  Copyright (C) 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

#ifndef __LIBMOD_GFX_EXPORTS
#define __LIBMOD_GFX_EXPORTS

/* ----------------------------------------------------------------- */

#include "bgddl.h"

/* --------------------------------------------------------------------------- */

#if defined(__BGDC__) || !defined(__STATIC__)

/* ----------------------------------------------------------------- */

#include "libmod_gfx.h"
#include <bgdcore/gfx/render_layout.h>
#include <bgdcore/gfx/state_layout.h>

#ifdef __BGDC__
/* bgdc estatico compila las tablas de constantes: necesita las constantes del core */
#include <SDL.h>
#ifdef USE_SDL2_GPU
#include <SDL_gpu.h>
#endif
#include <bgdcore/gfx/base.h>
#include <bgdcore/gfx/bitmap.h>
#include <bgdcore/gfx/blit.h>
#include <bgdcore/gfx/blend.h>
#include <bgdcore/gfx/font.h>
#include <bgdcore/gfx/text.h>
#include <bgdcore/gfx/media.h>
#include <bgdcore/gfx/pathfind.h>
#include <bgdcore/gfx/shaders.h>
#include <bgdcore/gfx/video.h>
#include <bgdcore/gfx/window.h>
#include <bgdcore/gfx/screen.h>
#include <bgdcore/gfx/glyph.h>
#include <bgdcore/gfx/scroll.h>
#ifndef C_SCREEN
#define C_SCREEN 0
#endif
#endif

/* ----------------------------------------------------------------- */

DLCONSTANT __bgdexport( libmod_gfx, constants_def )[] = {

    { "MODE_WINDOW"                     , TYPE_QWORD    , BGC_MODE_WINDOW                   },
    { "MODE_FULLSCREEN"                 , TYPE_QWORD    , BGC_MODE_FULLSCREEN               },

    { "MODE_WAITVSYNC"                  , TYPE_QWORD    , BGC_MODE_WAITVSYNC                },
    { "WAITVSYNC"                       , TYPE_QWORD    , BGC_MODE_WAITVSYNC                },

    { "MODE_GRAB_INPUT"                 , TYPE_QWORD    , BGC_MODE_GRAB_INPUT               },  /* GRAB INPUT */
    { "MODE_MODAL"                      , TYPE_QWORD    , BGC_MODE_GRAB_INPUT               },  /* GRAB INPUT */
    { "MODE_OPENGL"                     , TYPE_QWORD    , BGC_MODE_OPENGL                   },
    { "MODE_VULKAN"                     , TYPE_QWORD    , BGC_MODE_VULKAN                   },
    { "MODE_FRAMELESS"                  , TYPE_QWORD    , BGC_MODE_FRAMELESS                },  /* FRAMELESS window */

    { "SRA_PRESERVE"                    , TYPE_QWORD    , BGC_SRA_PRESERVE                  },
    { "SRA_OVERSCAN"                    , TYPE_QWORD    , BGC_SRA_OVERSCAN                  },
    { "SRA_FIT"                         , TYPE_QWORD    , BGC_SRA_FIT                       },

    /* --- */
    { "C_SCREEN"                        , TYPE_QWORD    , C_SCREEN                      },

    /* Flags para gr_blit */
    { "B_HMIRROR"                       , TYPE_QWORD    , BGC_B_HMIRROR                     },
    { "B_VMIRROR"                       , TYPE_QWORD    , BGC_B_VMIRROR                     },
    { "B_TRANSLUCENT"                   , TYPE_QWORD    , BGC_B_TRANSLUCENT                 },
    { "B_ABLEND"                        , TYPE_QWORD    , BGC_B_ABLEND                      },
    { "B_SBLEND"                        , TYPE_QWORD    , BGC_B_SBLEND                      },
    { "B_NOCOLORKEY"                    , TYPE_QWORD    , BGC_B_NOCOLORKEY                  },

    { "CPOINT_UNDEFINED"                , TYPE_QWORD    , BGC_CPOINT_UNDEFINED              },
    { "POINT_UNDEFINED"                 , TYPE_INT      , BGC_POINT_UNDEFINED               },

    { "BLEND_CUSTOM"                    , TYPE_INT      , BGC_BLEND_CUSTOM                  },
    { "BLEND_DISABLED"                  , TYPE_INT      , BGC_BLEND_DISABLED                },
    { "BLEND_NONE"                      , TYPE_INT      , BGC_BLEND_NONE                    },
    { "BLEND_NORMAL"                    , TYPE_INT      , BGC_BLEND_NORMAL                  },
    { "BLEND_PREMULTIPLIED_ALPHA"       , TYPE_INT      , BGC_BLEND_PREMULTIPLIED_ALPHA     },
    { "BLEND_MULTIPLY"                  , TYPE_INT      , BGC_BLEND_MULTIPLY                },
    { "BLEND_ADD"                       , TYPE_INT      , BGC_BLEND_ADD                     },
    { "BLEND_SUBTRACT"                  , TYPE_INT      , BGC_BLEND_SUBTRACT                },
    { "BLEND_MOD_ALPHA"                 , TYPE_INT      , BGC_BLEND_MOD_ALPHA               },
    { "BLEND_SET_ALPHA"                 , TYPE_INT      , BGC_BLEND_SET_ALPHA               },
    { "BLEND_SET"                       , TYPE_INT      , BGC_BLEND_SET                     },
    { "BLEND_NORMAL_KEEP_ALPHA"         , TYPE_INT      , BGC_BLEND_NORMAL_KEEP_ALPHA       },
    { "BLEND_NORMAL_ADD_ALPHA"          , TYPE_INT      , BGC_BLEND_NORMAL_ADD_ALPHA        },
    { "BLEND_NORMAL_FACTOR_ALPHA"       , TYPE_INT      , BGC_BLEND_NORMAL_FACTOR_ALPHA     },
    { "BLEND_ALPHA_MASK"                , TYPE_INT      , BGC_BLEND_ALPHA_MASK              },

#ifdef USE_SDL2
    { "GL_ZERO"                         , TYPE_QWORD    , BGC_GL_ZERO                             },
    { "GL_ONE"                          , TYPE_QWORD    , BGC_GL_ONE                             },
    { "GL_SRC_COLOR"                    , TYPE_QWORD    , BGC_GL_SRC_COLOR                        },
    { "GL_ONE_MINUS_SRC_COLOR"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_SRC_COLOR                        },
    { "GL_SRC_ALPHA"                    , TYPE_QWORD    , BGC_GL_SRC_ALPHA                        },
    { "GL_ONE_MINUS_SRC_ALPHA"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_SRC_ALPHA                        },
    { "GL_DST_ALPHA"                    , TYPE_QWORD    , BGC_GL_DST_ALPHA                        },
    { "GL_ONE_MINUS_DST_ALPHA"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_DST_ALPHA                        },
    { "GL_DST_COLOR"                    , TYPE_QWORD    , BGC_GL_DST_COLOR                        },
    { "GL_ONE_MINUS_DST_COLOR"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_DST_COLOR                        },
    { "GL_SRC_ALPHA_SATURATE"           , TYPE_QWORD    , BGC_GL_SRC_ALPHA_SATURATE                        },
    { "GL_CONSTANT_COLOR"               , TYPE_QWORD    , BGC_GL_CONSTANT_COLOR                        },
    { "GL_ONE_MINUS_CONSTANT_COLOR"     , TYPE_QWORD    , BGC_GL_ONE_MINUS_CONSTANT_COLOR                        },
    { "GL_CONSTANT_ALPHA"               , TYPE_QWORD    , BGC_GL_CONSTANT_ALPHA                        },
    { "GL_ONE_MINUS_CONSTANT_ALPHA"     , TYPE_QWORD    , BGC_GL_ONE_MINUS_CONSTANT_ALPHA                        },

    { "GL_FUNC_ADD"                     , TYPE_QWORD    , BGC_GL_FUNC_ADD                        },
    { "GL_MIN"                          , TYPE_QWORD    , BGC_GL_MIN                        },
    { "GL_MAX"                          , TYPE_QWORD    , BGC_GL_MAX                        },
    { "GL_FUNC_SUBTRACT"                , TYPE_QWORD    , BGC_GL_FUNC_SUBTRACT                        },
    { "GL_FUNC_REVERSE_SUBTRACT"        , TYPE_QWORD    , BGC_GL_FUNC_REVERSE_SUBTRACT                        },
#endif
#ifdef USE_SDL2_GPU
    { "GL_ZERO"                         , TYPE_QWORD    , BGC_GL_ZERO                 },
    { "GL_ONE"                          , TYPE_QWORD    , BGC_GL_ONE                  },
    { "GL_SRC_COLOR"                    , TYPE_QWORD    , BGC_GL_SRC_COLOR            },
    { "GL_ONE_MINUS_SRC_COLOR"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_SRC_COLOR        },
    { "GL_SRC_ALPHA"                    , TYPE_QWORD    , BGC_GL_SRC_ALPHA            },
    { "GL_ONE_MINUS_SRC_ALPHA"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_SRC_ALPHA  },
    { "GL_DST_ALPHA"                    , TYPE_QWORD    , BGC_GL_DST_ALPHA            },
    { "GL_ONE_MINUS_DST_ALPHA"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_DST_ALPHA  },
    { "GL_DST_COLOR"                    , TYPE_QWORD    , BGC_GL_DST_COLOR            },
    { "GL_ONE_MINUS_DST_COLOR"          , TYPE_QWORD    , BGC_GL_ONE_MINUS_DST_COLOR        },
    { "GL_SRC_ALPHA_SATURATE"           , TYPE_QWORD    , BGC_GL_SRC_ALPHA_SATURATE                        },
    { "GL_CONSTANT_COLOR"               , TYPE_QWORD    , BGC_GL_CONSTANT_COLOR                        },
    { "GL_ONE_MINUS_CONSTANT_COLOR"     , TYPE_QWORD    , BGC_GL_ONE_MINUS_CONSTANT_COLOR                        },
    { "GL_CONSTANT_ALPHA"               , TYPE_QWORD    , BGC_GL_CONSTANT_ALPHA                        },
    { "GL_ONE_MINUS_CONSTANT_ALPHA"     , TYPE_QWORD    , BGC_GL_ONE_MINUS_CONSTANT_ALPHA                        },

    { "GL_FUNC_ADD"                     , TYPE_QWORD    , BGC_GL_FUNC_ADD                    },
    { "GL_MIN"                          , TYPE_QWORD    , BGC_GL_MIN                        },
    { "GL_MAX"                          , TYPE_QWORD    , BGC_GL_MAX                        },
    { "GL_FUNC_SUBTRACT"                , TYPE_QWORD    , BGC_GL_FUNC_SUBTRACT               },
    { "GL_FUNC_REVERSE_SUBTRACT"        , TYPE_QWORD    , BGC_GL_FUNC_REVERSE_SUBTRACT       },
#endif

    { "SHADER_LANGUAGE_NONE"            , TYPE_QWORD    , BGC_SHADER_LANGUAGE_NONE          },
    { "SHADER_LANGUAGE_ARB_ASSEMBLY"    , TYPE_QWORD    , BGC_SHADER_LANGUAGE_ARB_ASSEMBLY  },
    { "SHADER_LANGUAGE_GLSL"            , TYPE_QWORD    , BGC_SHADER_LANGUAGE_GLSL          },
    { "SHADER_LANGUAGE_GLSLES"          , TYPE_QWORD    , BGC_SHADER_LANGUAGE_GLSLES        },
    { "SHADER_LANGUAGE_HLSL"            , TYPE_QWORD    , BGC_SHADER_LANGUAGE_HLSL          },
    { "SHADER_LANGUAGE_CG"              , TYPE_QWORD    , BGC_SHADER_LANGUAGE_CG            },

    /* Scroll */
    { "C_SCROLL"                        , TYPE_QWORD    , BGC_C_SCROLL                      },

    { "C_0"                             , TYPE_QWORD    , 1LL << 0                      },
    { "C_1"                             , TYPE_QWORD    , 1LL << 1                      },
    { "C_2"                             , TYPE_QWORD    , 1LL << 2                      },
    { "C_3"                             , TYPE_QWORD    , 1LL << 3                      },
    { "C_4"                             , TYPE_QWORD    , 1LL << 4                      },
    { "C_5"                             , TYPE_QWORD    , 1LL << 5                      },
    { "C_6"                             , TYPE_QWORD    , 1LL << 6                      },
    { "C_7"                             , TYPE_QWORD    , 1LL << 7                      },
    { "C_8"                             , TYPE_QWORD    , 1LL << 8                      },
    { "C_9"                             , TYPE_QWORD    , 1LL << 9                      },
    { "C_10"                            , TYPE_QWORD    , 1LL << 10                     },
    { "C_11"                            , TYPE_QWORD    , 1LL << 11                     },
    { "C_12"                            , TYPE_QWORD    , 1LL << 12                     },
    { "C_13"                            , TYPE_QWORD    , 1LL << 13                     },
    { "C_14"                            , TYPE_QWORD    , 1LL << 14                     },
    { "C_15"                            , TYPE_QWORD    , 1LL << 15                     },
    { "C_16"                            , TYPE_QWORD    , 1LL << 16                     },
    { "C_17"                            , TYPE_QWORD    , 1LL << 17                     },
    { "C_18"                            , TYPE_QWORD    , 1LL << 18                     },
    { "C_19"                            , TYPE_QWORD    , 1LL << 19                     },
    { "C_20"                            , TYPE_QWORD    , 1LL << 20                     },
    { "C_21"                            , TYPE_QWORD    , 1LL << 21                     },
    { "C_22"                            , TYPE_QWORD    , 1LL << 22                     },
    { "C_23"                            , TYPE_QWORD    , 1LL << 23                     },
    { "C_24"                            , TYPE_QWORD    , 1LL << 24                     },
    { "C_25"                            , TYPE_QWORD    , 1LL << 25                     },
    { "C_26"                            , TYPE_QWORD    , 1LL << 26                     },
    { "C_27"                            , TYPE_QWORD    , 1LL << 27                     },
    { "C_28"                            , TYPE_QWORD    , 1LL << 28                     },
    { "C_29"                            , TYPE_QWORD    , 1LL << 29                     },
    { "C_30"                            , TYPE_QWORD    , 1LL << 30                     },
    { "C_31"                            , TYPE_QWORD    , 1LL << 31                     },
    { "C_32"                            , TYPE_QWORD    , 1LL << 32                     },
    { "C_33"                            , TYPE_QWORD    , 1LL << 33                     },
    { "C_34"                            , TYPE_QWORD    , 1LL << 34                     },
    { "C_35"                            , TYPE_QWORD    , 1LL << 35                     },
    { "C_36"                            , TYPE_QWORD    , 1LL << 36                     },
    { "C_37"                            , TYPE_QWORD    , 1LL << 37                     },
    { "C_38"                            , TYPE_QWORD    , 1LL << 38                     },
    { "C_39"                            , TYPE_QWORD    , 1LL << 39                     },
    { "C_40"                            , TYPE_QWORD    , 1LL << 40                     },
    { "C_41"                            , TYPE_QWORD    , 1LL << 41                     },
    { "C_42"                            , TYPE_QWORD    , 1LL << 42                     },
    { "C_43"                            , TYPE_QWORD    , 1LL << 43                     },
    { "C_44"                            , TYPE_QWORD    , 1LL << 44                     },
    { "C_45"                            , TYPE_QWORD    , 1LL << 45                     },
    { "C_46"                            , TYPE_QWORD    , 1LL << 46                     },
    { "C_47"                            , TYPE_QWORD    , 1LL << 47                     },
    { "C_48"                            , TYPE_QWORD    , 1LL << 48                     },
    { "C_49"                            , TYPE_QWORD    , 1LL << 49                     },
    { "C_50"                            , TYPE_QWORD    , 1LL << 50                     },
    { "C_51"                            , TYPE_QWORD    , 1LL << 51                     },
    { "C_52"                            , TYPE_QWORD    , 1LL << 52                     },
    { "C_53"                            , TYPE_QWORD    , 1LL << 53                     },
    { "C_54"                            , TYPE_QWORD    , 1LL << 54                     },
    { "C_55"                            , TYPE_QWORD    , 1LL << 55                     },
    { "C_56"                            , TYPE_QWORD    , 1LL << 56                     },
    { "C_57"                            , TYPE_QWORD    , 1LL << 57                     },
    { "C_58"                            , TYPE_QWORD    , 1LL << 58                     },
    { "C_59"                            , TYPE_QWORD    , 1LL << 59                     },
    { "C_60"                            , TYPE_QWORD    , 1LL << 60                     },
    { "C_61"                            , TYPE_QWORD    , 1LL << 61                     },
    { "C_62"                            , TYPE_QWORD    , 1LL << 62                     },
    { "C_63"                            , TYPE_QWORD    , 1ULL << 63                    },

    { "G_WIDE"                          , TYPE_INT      , G_WIDE                                },    /* Obsolete */
    { "G_WIDTH"                         , TYPE_INT      , BGC_G_WIDTH                               },
    { "G_HEIGHT"                        , TYPE_INT      , BGC_G_HEIGHT                              },
    { "G_CENTER_X"                      , TYPE_INT      , BGC_G_CENTER_X                            },
    { "G_X_CENTER"                      , TYPE_INT      , BGC_G_X_CENTER                            },
    { "G_CENTER_Y"                      , TYPE_INT      , BGC_G_CENTER_Y                            },
    { "G_Y_CENTER"                      , TYPE_INT      , BGC_G_Y_CENTER                            },
    { "G_DEPTH"                         , TYPE_INT      , BGC_G_DEPTH                               },

    { "B_CLEAR"                         , TYPE_INT      , BGC_B_CLEAR                               },

    { "Q_NEAREST"                       , TYPE_INT      , Q_NEAREST                             },
    { "Q_LINEAR"                        , TYPE_INT      , Q_LINEAR                              },
    { "Q_BEST"                          , TYPE_INT      , Q_BEST                                },
#ifdef USE_SDL2_GPU
    { "Q_MIPMAP"                        , TYPE_INT      , Q_MIPMAP                              },
#else
    { "Q_MIPMAP"                        , TYPE_INT      , -1                                    },
#endif
    { "CHARSET_ISO8859"                 , TYPE_INT      , BGC_CHARSET_ISO8859                       },
    { "CHARSET_CP850"                   , TYPE_INT      , BGC_CHARSET_CP850                         },
    { "CHARSET_UTF8"                    , TYPE_INT      , BGC_CHARSET_UTF8                          },

    /* flags of scroll_start */
    { "SCROLL_HWRAP"                    , TYPE_INT      , BGC_SCROLL_HWRAP                          },
    { "SCROLL_VWRAP"                    , TYPE_INT      , BGC_SCROLL_VWRAP                          },
    { "SCROLL_BACK_HWRAP"               , TYPE_INT      , BGC_SCROLL_BACK_HWRAP                     },
    { "SCROLL_BACK_VWRAP"               , TYPE_INT      , BGC_SCROLL_BACK_VWRAP                     },

    { "NFB_VARIABLEWIDTH"               , TYPE_INT      , BGC_NFB_VARIABLEWIDTH                     },
    { "NFB_FIXEDWIDTH"                  , TYPE_INT      , BGC_NFB_FIXEDWIDTH                        },
    { "NFB_FIXEDWIDTHCENTER"            , TYPE_INT      , BGC_NFB_FIXEDWIDTHCENTER                  },

    /* Text */

    { "ALL_TEXT"                        , TYPE_INT      , BGC_ALL_TEXT                                     },

    /* Texts align */

    { "ALIGN_TOP_LEFT"                  , TYPE_INT      , BGC_ALIGN_TOP_LEFT                        },
    { "ALIGN_TOP"                       , TYPE_INT      , BGC_ALIGN_TOP                             },
    { "ALIGN_TOP_RIGHT"                 , TYPE_INT      , BGC_ALIGN_TOP_RIGHT                       },
    { "ALIGN_CENTER_LEFT"               , TYPE_INT      , BGC_ALIGN_CENTER_LEFT                     },
    { "ALIGN_CENTER"                    , TYPE_INT      , BGC_ALIGN_CENTER                          },
    { "ALIGN_CENTER_RIGHT"              , TYPE_INT      , BGC_ALIGN_CENTER_RIGHT                    },
    { "ALIGN_BOTTOM_LEFT"               , TYPE_INT      , BGC_ALIGN_BOTTOM_LEFT                     },
    { "ALIGN_BOTTOM"                    , TYPE_INT      , BGC_ALIGN_BOTTOM                          },
    { "ALIGN_BOTTOM_RIGHT"              , TYPE_INT      , BGC_ALIGN_BOTTOM_RIGHT                    },

    /* Pathfind */

    { "PF_DIAG"                         , TYPE_INT      , BGC_PF_DIAG                               }, /* Allow the pathfinding from using diagonal paths. */

    { "PF_MANHATTAN"                    , TYPE_INT      , BGC_PF_MANHATTAN                },
    { "PF_EUCLIDEAN"                    , TYPE_INT      , BGC_PF_EUCLIDEAN                },
    { "PF_OCTILE"                       , TYPE_INT      , BGC_PF_OCTILE                   },
    { "PF_CHEBYSHEV"                    , TYPE_INT      , BGC_PF_CHEBYSHEV                },

    { "TEXT_TEXT"                       , TYPE_INT      , BGC_TEXT_TEXT                             },
    { "TEXT_STRING"                     , TYPE_INT      , BGC_TEXT_STRING                           },
    { "TEXT_INT"                        , TYPE_INT      , BGC_TEXT_INT                              },
    { "TEXT_QWORD"                      , TYPE_INT      , BGC_TEXT_QWORD                            },
    { "TEXT_INT32"                      , TYPE_INT      , BGC_TEXT_INT32                            },
    { "TEXT_DWORD"                      , TYPE_INT      , BGC_TEXT_DWORD                            },
    { "TEXT_SHORT"                      , TYPE_INT      , BGC_TEXT_SHORT                            },
    { "TEXT_WORD"                       , TYPE_INT      , BGC_TEXT_WORD                             },
    { "TEXT_SBYTE"                      , TYPE_INT      , BGC_TEXT_SBYTE                            },
    { "TEXT_BYTE"                       , TYPE_INT      , BGC_TEXT_BYTE                             },
    { "TEXT_CHAR"                       , TYPE_INT      , BGC_TEXT_CHAR                             },
    { "TEXT_DOUBLE"                     , TYPE_INT      , BGC_TEXT_DOUBLE                           },
    { "TEXT_FLOAT"                      , TYPE_INT      , BGC_TEXT_FLOAT                            },
    { "TEXT_POINTER"                    , TYPE_INT      , BGC_TEXT_POINTER                          },
    { "TEXT_CHARARRAY"                  , TYPE_INT      , BGC_TEXT_CHARARRAY                        },

    { "SHAPE_BOX"                       , TYPE_INT      , BGC_BITMAP_CB_SHAPE_BOX                   },
    { "SHAPE_CIRCLE"                    , TYPE_INT      , BGC_BITMAP_CB_SHAPE_CIRCLE                },
    { "GRAPH_SIZE"                      , TYPE_INT      , BGC_BITMAP_CB_CIRCLE_GRAPH_SIZE           },
    { "GRAPH_WIDTH"                     , TYPE_INT      , BGC_BITMAP_CB_CIRCLE_GRAPH_WIDTH          },
    { "GRAPH_HEIGHT"                    , TYPE_INT      , BGC_BITMAP_CB_CIRCLE_GRAPH_HEIGHT         },
    { "GRAPH_MIN_SIZE"                  , TYPE_INT      , BGC_BITMAP_CB_CIRCLE_GRAPH_MIN_SIZE       },
    { "GRAPH_MAX_SIZE"                  , TYPE_INT      , BGC_BITMAP_CB_CIRCLE_GRAPH_MAX_SIZE       },
    { "GRAPH_AVERAGE_SIZE"              , TYPE_INT      , BGC_BITMAP_CB_CIRCLE_GRAPH_AVERAGE_SIZE   },

    /* MEDIA */

    { "MEDIA_STATUS_ERROR"              , TYPE_INT      , BGC_MEDIA_STATUS_ERROR                    },
    { "MEDIA_STATUS_PLAYING"            , TYPE_INT      , BGC_MEDIA_STATUS_PLAYING                  },
    { "MEDIA_STATUS_PAUSED"             , TYPE_INT      , BGC_MEDIA_STATUS_PAUSED                   },
    { "MEDIA_STATUS_STOPPED"            , TYPE_INT      , BGC_MEDIA_STATUS_STOPPED                  },
    { "MEDIA_STATUS_ENDED"              , TYPE_INT      , BGC_MEDIA_STATUS_ENDED                    },

    { "SHADER_IMAGE"                    , TYPE_INT      , BGC_SHADER_IMAGE                          },
#if 0
    { "ATTRIBUTE_INT"                   , TYPE_INT      , BGC_ATTRIBUTE_INT                         },
    { "ATTRIBUTE_INT_ARRAY"             , TYPE_INT      , BGC_ATTRIBUTE_INT_ARRAY                   },
    { "ATTRIBUTE_UINT"                  , TYPE_INT      , BGC_ATTRIBUTE_UINT                        },
    { "ATTRIBUTE_UINT_ARRAY"            , TYPE_INT      , BGC_ATTRIBUTE_UINT_ARRAY                  },
    { "ATTRIBUTE_FLOAT"                 , TYPE_INT      , BGC_ATTRIBUTE_FLOAT                       },
    { "ATTRIBUTE_FLOAT_ARRAY"           , TYPE_INT      , BGC_ATTRIBUTE_FLOAT_ARRAY                 },
#endif
    { "UNIFORM_INT"                     , TYPE_INT      , BGC_UNIFORM_INT                           },
    { "UNIFORM_INT_ARRAY"               , TYPE_INT      , BGC_UNIFORM_INT_ARRAY                     },
    { "UNIFORM_INT2_ARRAY"              , TYPE_INT      , BGC_UNIFORM_INT2_ARRAY                    },
    { "UNIFORM_INT3_ARRAY"              , TYPE_INT      , BGC_UNIFORM_INT3_ARRAY                    },
    { "UNIFORM_INT4_ARRAY"              , TYPE_INT      , BGC_UNIFORM_INT4_ARRAY                    },
    { "UNIFORM_UINT"                    , TYPE_INT      , BGC_UNIFORM_UINT                          },
    { "UNIFORM_UINT_ARRAY"              , TYPE_INT      , BGC_UNIFORM_UINT_ARRAY                    },
    { "UNIFORM_UINT2_ARRAY"             , TYPE_INT      , BGC_UNIFORM_UINT2_ARRAY                   },
    { "UNIFORM_UINT3_ARRAY"             , TYPE_INT      , BGC_UNIFORM_UINT3_ARRAY                   },
    { "UNIFORM_UINT4_ARRAY"             , TYPE_INT      , BGC_UNIFORM_UINT4_ARRAY                   },
    { "UNIFORM_FLOAT"                   , TYPE_INT      , BGC_UNIFORM_FLOAT                         },
    { "UNIFORM_FLOAT_ARRAY"             , TYPE_INT      , BGC_UNIFORM_FLOAT_ARRAY                   },
    { "UNIFORM_FLOAT2_ARRAY"            , TYPE_INT      , BGC_UNIFORM_FLOAT2_ARRAY                  },
    { "UNIFORM_FLOAT3_ARRAY"            , TYPE_INT      , BGC_UNIFORM_FLOAT3_ARRAY                  },
    { "UNIFORM_FLOAT4_ARRAY"            , TYPE_INT      , BGC_UNIFORM_FLOAT4_ARRAY                  },
    { "UNIFORM_MATRIX"                  , TYPE_INT      , BGC_UNIFORM_MATRIX                        },

    /* Display orientation */

    { "ORIENTATION_UNKNOWN"             , TYPE_INT      , BGC_ORIENTATION_UNKNOWN               },
    { "ORIENTATION_LANDSCAPE"           , TYPE_INT      , BGC_ORIENTATION_LANDSCAPE             },
    { "ORIENTATION_LANDSCAPE_FLIPPED"   , TYPE_INT      , BGC_ORIENTATION_LANDSCAPE_FLIPPED     },
    { "ORIENTATION_PORTRAIT"            , TYPE_INT      , BGC_ORIENTATION_PORTRAIT              },
    { "ORIENTATION_PORTRAIT_FLIPPED"    , TYPE_INT      , BGC_ORIENTATION_PORTRAIT_FLIPPED      },

    { NULL                              , 0             , 0                                     }
} ;

/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */
/* Definicion de variables globales (usada en tiempo de compilacion) */

char * __bgdexport( libmod_gfx, types_def ) =
    /* m_draw */
    "TYPE G_POINT\n"
    "   INT x=0;\n"
    "   INT y=0;\n"
    "END\n"

    "TYPE G_POINTW\n"
    "   INT32 x=0;\n"
    "   INT32 y=0;\n"
    "END\n"

    "TYPE G_POINTF\n"
    "   FLOAT x=0;\n"
    "   FLOAT y=0;\n"
    "END\n"

    "TYPE G_POINTD\n"
    "   DOUBLE x=0;\n"
    "   DOUBLE y=0;\n"
    "END\n"

    "TYPE G_RECT\n"
    "   INT x=0;\n"
    "   INT y=0;\n"
    "   INT w=0;\n"
    "   INT h=0;\n"
    "END\n"

    "TYPE G_RECTW\n"
    "   INT32 x=0;\n"
    "   INT32 y=0;\n"
    "   INT32 w=0;\n"
    "   INT32 h=0;\n"
    "END\n"

    "TYPE G_RECTF\n"
    "   FLOAT x=0;\n"
    "   FLOAT y=0;\n"
    "   FLOAT w=0;\n"
    "   FLOAT h=0;\n"
    "END\n"

    "TYPE G_RECTD\n"
    "   DOUBLE x=0;\n"
    "   DOUBLE y=0;\n"
    "   DOUBLE w=0;\n"
    "   DOUBLE h=0;\n"
    "END\n"

    "TYPE G_CUSTOM_BLENDMODE\n"
    "   INT src_rgb;\n"
    "   INT dst_rgb;\n"
    "   INT src_alpha;\n"
    "   INT dst_alpha;\n"
    "   INT equation_rgb;\n"
    "   INT equation_alpha;\n"
    "END\n"
    ;


/* ----------------------------------------------------------------- */

/* --------------------------------------------------------------------------- */

char * __bgdexport( libmod_gfx, globals_def ) =

    /* screen ... scroll[] y mouse: salen de las mismas tablas que las structs del core (bgdcore/gfx/state_layout.h) */
    BGC_GFX_GLOBALS_DCB_TEXT

    ;

/* --------------------------------------------------------------------------- */

char * __bgdexport( libmod_gfx, locals_def ) =

    /* render y colision: salen de la misma tabla que las structs del core (bgdcore/gfx/render_layout.h) */
    BGC_RENDER_DCB_TEXT
    BGC_COLLIDER_DCB_TEXT
    ;
#endif

/* --------------------------------------------------------------------------- */

DLSYSFUNCS  __bgdexport( libmod_gfx, functions_exports )[] = {

    /* f_grproc */
    FUNC( "ADVANCE"             , "D"               , TYPE_INT        , libmod_gfx_advance              ),
    FUNC( "XADVANCE"            , "ID"              , TYPE_INT        , libmod_gfx_xadvance             ),

    FUNC( "GET_ANGLE"           , "I"               , TYPE_INT        , libmod_gfx_get_angle            ),
    FUNC( "GET_ANGLE"           , "II"              , TYPE_INT        , libmod_gfx_get_angle2           ),
    FUNC( "GET_DIST"            , "I"               , TYPE_DOUBLE     , libmod_gfx_get_dist             ),
    FUNC( "GET_DIST"            , "II"              , TYPE_DOUBLE     , libmod_gfx_get_dist2            ),

    FUNC( "GET_REAL_POINT"      , "IDDPP"           , TYPE_INT        , libmod_gfx_get_real_point3      ),
    FUNC( "GET_REAL_POINT"      , "IIPP"            , TYPE_INT        , libmod_gfx_get_real_point2      ),
    FUNC( "GET_REAL_POINT"      , "IPP"             , TYPE_INT        , libmod_gfx_get_real_point       ),

    FUNC( "COLLISION"           , "II"              , TYPE_INT        , libmod_gfx_collision2           ),
    FUNC( "COLLISION"           , "I"               , TYPE_INT        , libmod_gfx_collision            ),

    /* scroll */
    FUNC( "SCROLL_START"        , "IIIIIIIII"       , TYPE_INT        , libmod_gfx_scroll_start2        ),
    FUNC( "SCROLL_START"        , "IIIIIII"         , TYPE_INT        , libmod_gfx_scroll_start         ),
    FUNC( "SCROLL_START"        , "IIIIII"          , TYPE_INT        , libmod_gfx_scroll_start3        ),
    FUNC( "SCROLL_STOP"         , "I"               , TYPE_INT        , libmod_gfx_scroll_stop          ),
    FUNC( "SCROLL_MOVE"         , "I"               , TYPE_INT        , libmod_gfx_scroll_move          ),

    /* Regiones */
    FUNC( "REGION_DEFINE"       , "IIIII"           , TYPE_INT        , libmod_gfx_define_region        ),
    FUNC( "REGION_OUT"          , "II"              , TYPE_INT        , libmod_gfx_out_region           ),

    /* Video */
    FUNC( "SCREEN_GET"          , ""                , TYPE_INT        , libmod_gfx_get_screen           ),

    FUNC( "RGB"                 , "BBB"             , TYPE_INT        , libmod_gfx_rgb                  ),
    FUNC( "RGB"                 , "IIBBB"           , TYPE_INT        , libmod_gfx_rgb_map              ),
    FUNC( "RGBA"                , "BBBB"            , TYPE_INT        , libmod_gfx_rgba                 ),
    FUNC( "RGBA"                , "IIBBBB"          , TYPE_INT        , libmod_gfx_rgba_map             ),
    FUNC( "RGB_GET"             , "IPPP"            , TYPE_INT        , libmod_gfx_get_rgb              ),
    FUNC( "RGB_GET"             , "IIIPPP"          , TYPE_INT        , libmod_gfx_get_rgb_map          ),
    FUNC( "RGBA_GET"            , "IPPPP"           , TYPE_INT        , libmod_gfx_get_rgba             ),
    FUNC( "RGBA_GET"            , "IIIPPPP"         , TYPE_INT        , libmod_gfx_get_rgba_map         ),

    FUNC( "FADE"                , "IIIII"           , TYPE_INT        , libmod_gfx_fade                 ),
    FUNC( "FADE"                , "IIIIII"          , TYPE_INT        , libmod_gfx_fade_region          ),
    FUNC( "FADE_ON"             , "I"               , TYPE_INT        , libmod_gfx_fade_on              ),
    FUNC( "FADE_ON"             , "II"              , TYPE_INT        , libmod_gfx_fade_on_region       ),
    FUNC( "FADE_OFF"            , "I"               , TYPE_INT        , libmod_gfx_fade_off             ),
    FUNC( "FADE_OFF"            , "II"              , TYPE_INT        , libmod_gfx_fade_off_region      ),

    /* Video */
    FUNC( "SET_MODE"            , "II"              , TYPE_INT        , libmod_gfx_set_mode             ),
    FUNC( "SET_MODE"            , "III"             , TYPE_INT        , libmod_gfx_set_mode_extended    ),
    FUNC( "GET_RENDERER"        , ""                , TYPE_STRING     , libmod_gfx_get_renderer         ),
    FUNC( "SET_FPS"             , "II"              , TYPE_INT        , libmod_gfx_set_fps              ),

    FUNC( "WINDOW_SET_TITLE"    , "S"               , TYPE_INT        , libmod_gfx_set_title            ),
    FUNC( "WINDOW_SET_ICON"     , "II"              , TYPE_INT        , libmod_gfx_set_icon             ),
    FUNC( "WINDOW_MOVE"         , "II"              , TYPE_INT        , libmod_gfx_move_window          ),
    FUNC( "WINDOW_SET_POS"      , "II"              , TYPE_INT        , libmod_gfx_move_window          ),
    FUNC( "WINDOW_GET_POS"      , "PP"              , TYPE_INT        , libmod_gfx_get_window_pos       ),
    FUNC( "WINDOW_GET_SIZE"     , "PPPPPP"          , TYPE_INT        , libmod_gfx_get_window_size      ),
    FUNC( "DESKTOP_GET_SIZE"    , "PP"              , TYPE_INT        , libmod_gfx_get_desktop_size     ),

    FUNC( "WINDOW_HIDE"         , ""                , TYPE_INT        , libmod_gfx_hide_window          ),
    FUNC( "WINDOW_SHOW"         , ""                , TYPE_INT        , libmod_gfx_show_window          ),
    FUNC( "WINDOW_MINIMIZE"     , ""                , TYPE_INT        , libmod_gfx_minimize             ),
    FUNC( "WINDOW_MAXIMIZE"     , ""                , TYPE_INT        , libmod_gfx_maximize             ),
    FUNC( "WINDOW_RAISE"        , ""                , TYPE_INT        , libmod_gfx_raise_window         ),
    FUNC( "WINDOW_RESTORE"      , ""                , TYPE_INT        , libmod_gfx_restore_window       ),

    FUNC( "DISPLAY_GET_ORIENTATION", ""             , TYPE_INT        , libmod_gfx_get_display_orientation  ),
    FUNC( "WINDOW_SET_DPI_AWARE", ""                , TYPE_INT        , libmod_gfx_set_dpi_aware            ),


    /* Texts */
    FUNC( "WRITE"               , "IIIIS"           , TYPE_INT        , libmod_gfx_text_write           ),
    FUNC( "WRITE"               , "IIIIIS"          , TYPE_INT        , libmod_gfx_text_write2          ),
    FUNC( "WRITE_MOVE"          , "III"             , TYPE_INT        , libmod_gfx_text_move            ),
    FUNC( "WRITE_MOVE"          , "IIII"            , TYPE_INT        , libmod_gfx_text_move2           ),
    FUNC( "WRITE_DELETE"        , "I"               , TYPE_INT        , libmod_gfx_text_delete          ),
    FUNC( "WRITE_IN_MAP"        , "ISI"             , TYPE_INT        , libmod_gfx_text_write_in_map    ),
    FUNC( "WRITE_IN_MAP"        , "IIIIISI"         , TYPE_INT        , libmod_gfx_text_write_in_map2   ),

    FUNC( "TEXT_WIDTH"          , "IS"              , TYPE_INT        , libmod_gfx_text_width           ),
    FUNC( "TEXT_HEIGHT"         , "IS"              , TYPE_INT        , libmod_gfx_text_height          ),

    /* Extended Write */
    FUNC( "WRITE_VAR"           , "IIIIV++"         , TYPE_INT        , libmod_gfx_text_write_var       ),
    FUNC( "WRITE_VAR"           , "IIIIIV++"        , TYPE_INT        , libmod_gfx_text_write_var2      ),
    FUNC( "WRITE_VALUE"         , "IIIIIP"          , TYPE_INT        , libmod_gfx_text_write_value     ),
    FUNC( "WRITE_VALUE"         , "IIIIIIP"         , TYPE_INT        , libmod_gfx_text_write_value2    ),

    FUNC( "WRITE_GET_RGBA"      , "IPPPP"           , TYPE_INT        , libmod_gfx_text_get_rgba        ),
    FUNC( "WRITE_SET_RGBA"      , "IBBBB"           , TYPE_INT        , libmod_gfx_text_set_rgba        ),

    /* Maps */
    FUNC( "MAP_BLOCK_COPY"      , "IIIIIIIIIII"     , TYPE_INT        , libmod_gfx_map_block_copy       ),
    FUNC( "MAP_BLOCK_COPY"      , "IIIIIIIIIIIBBBB" , TYPE_INT        , libmod_gfx_map_block_copy2      ),
    FUNC( "MAP_BLOCK_COPY"      , "IIIIIIIIIIIBBBBI", TYPE_INT        , libmod_gfx_map_block_copy3      ),
    FUNC( "MAP_BLOCK_COPY"      , "IIIIIIIIIIIBBBBIIIIIII", TYPE_INT  , libmod_gfx_map_block_copy4      ),
    FUNC( "MAP_BLOCK_COPY"      , "IIIIIIIIII"      , TYPE_INT        , libmod_gfx_map_block_copy5      ),
    FUNC( "MAP_PUT"             , "IIIIII"          , TYPE_INT        , libmod_gfx_map_put              ),
    FUNC( "MAP_PUT"             , "IIIIIIIIIIBBBB"  , TYPE_INT        , libmod_gfx_map_put2             ),
    FUNC( "MAP_PUT"             , "IIIIIIIIIIBBBBI" , TYPE_INT        , libmod_gfx_map_put3             ),
    FUNC( "MAP_PUT"             , "IIIIIIIIIIBBBBIIIIIII", TYPE_INT   , libmod_gfx_map_put4             ),
    FUNC( "MAP_NEW"             , "II"              , TYPE_INT        , libmod_gfx_new_map              ),
    FUNC( "MAP_NEW"             , "III"             , TYPE_INT        , libmod_gfx_new_map_extend       ),
    FUNC( "MAP_CLEAR"           , "II"              , TYPE_INT        , libmod_gfx_map_clear            ),
    FUNC( "MAP_CLEAR"           , "III"             , TYPE_INT        , libmod_gfx_map_clear2           ),
    FUNC( "MAP_CLEAR"           , "IIIIII"          , TYPE_INT        , libmod_gfx_map_clear3           ),
    FUNC( "MAP_CLEAR"           , "IIIIIII"         , TYPE_INT        , libmod_gfx_map_clear4           ),
    FUNC( "MAP_CLONE"           , "II"              , TYPE_INT        , libmod_gfx_map_clone            ),
    FUNC( "MAP_NAME"            , "II"              , TYPE_STRING     , libmod_gfx_map_name             ),
    FUNC( "MAP_SET_NAME"        , "IIS"             , TYPE_INT        , libmod_gfx_map_set_name         ),
    FUNC( "MAP_EXISTS"          , "II"              , TYPE_INT        , libmod_gfx_map_exists           ),
    FUNC( "MAP_DEL"             , "II"              , TYPE_INT        , libmod_gfx_unload_map           ),
    FUNC( "MAP_UNLOAD"          , "II"              , TYPE_INT        , libmod_gfx_unload_map           ),
    FUNC( "MAP_LOAD"            , "S"               , TYPE_INT        , libmod_gfx_load_map             ),
    FUNC( "MAP_LOAD"            , "SP"              , TYPE_INT        , libmod_gfx_bgload_map           ),
    FUNC( "MAP_SAVE"            , "IIS"             , TYPE_INT        , libmod_gfx_map_save             ),
//    FUNC( "MAP_BUFFER"          , "II"              , TYPE_POINTER  , libmod_gfx_map_buffer           ),
    FUNC( "MAP_GET_PIXEL"       , "IIII"            , TYPE_INT        , libmod_gfx_map_get_pixel        ),
    FUNC( "MAP_PUT_PIXEL"       , "IIIII"           , TYPE_INT        , libmod_gfx_map_put_pixel        ),

    /* FPG */
    FUNC( "FPG_ADD"             , "IIII"            , TYPE_INT        , libmod_gfx_fpg_add              ),
    FUNC( "FPG_NEW"             , ""                , TYPE_INT        , libmod_gfx_fpg_new              ),
    FUNC( "FPG_EXISTS"          , "I"               , TYPE_INT        , libmod_gfx_fpg_exists           ),
    FUNC( "FPG_LOAD"            , "S"               , TYPE_INT        , libmod_gfx_load_fpg             ),
    FUNC( "FPG_LOAD"            , "SP"              , TYPE_INT        , libmod_gfx_bgload_fpg           ),
//    FUNC( "FPG_SAVE"            , "IS"              , TYPE_INT        , libmod_gfx_save_fpg             ),
    FUNC( "FPG_DEL"             , "I"               , TYPE_INT        , libmod_gfx_unload_fpg           ),
    FUNC( "FPG_UNLOAD"          , "I"               , TYPE_INT        , libmod_gfx_unload_fpg           ),

    /* Graphic information */
    FUNC( "MAP_INFO_SET"        , "IIII"            , TYPE_INT        , libmod_gfx_graphic_set          ),
    FUNC( "MAP_INFO"            , "IIII"            , TYPE_INT        , libmod_gfx_graphic_set          ),
    FUNC( "MAP_INFO"            , "III"             , TYPE_INT        , libmod_gfx_graphic_info         ),

    FUNC( "GRAPHIC_SET"         , "IIII"            , TYPE_INT        , libmod_gfx_graphic_set          ),
    FUNC( "GRAPHIC_INFO"        , "III"             , TYPE_INT        , libmod_gfx_graphic_info         ),

    /* Control points */
    FUNC( "POINT_GET"           , "IIIPP"           , TYPE_INT        , libmod_gfx_get_point            ),
    FUNC( "POINT_SET"           , "IIIII"           , TYPE_INT        , libmod_gfx_set_point            ),
    FUNC( "CENTER_SET"          , "IIII"            , TYPE_INT        , libmod_gfx_set_center           ),
    FUNC( "POINT_GET_TOTAL"     , "II"              , TYPE_INT        , libmod_gfx_get_point_total       ),

    /* Control boxes */
    FUNC( "BOX_SET"             , "IIIIIIII"        , TYPE_INT        , libmod_gfx_set_box              ),
    FUNC( "BOX_SET"             , "IIIIII"          , TYPE_INT        , libmod_gfx_set_box2             ), // use my instance_graph
    FUNC( "BOX_GET"             , "IIIPPPPP"        , TYPE_INT        , libmod_gfx_get_box              ),
    FUNC( "BOX_GET"             , "IPPPPP"          , TYPE_INT        , libmod_gfx_get_box2             ), // use my instance_graph
    FUNC( "BOX_GET_BY_POS"      , "IIIPPPPPP"       , TYPE_INT        , libmod_gfx_get_box_by_pos       ),
    FUNC( "BOX_GET_BY_POS"      , "IPPPPPP"         , TYPE_INT        , libmod_gfx_get_box_by_pos2      ), // use my instance_graph
    FUNC( "BOX_REMOVE"          , "III"             , TYPE_INT        , libmod_gfx_remove_box           ),
    FUNC( "BOX_REMOVE"          , "I"               , TYPE_INT        , libmod_gfx_remove_box2          ), // use my instance_graph
    FUNC( "BOX_GET_REAL_VERTEX" , "IIIIPP"          , TYPE_INT        , libmod_gfx_get_real_box_vertex2 ), // with instance
    FUNC( "BOX_GET_REAL_VERTEX" , "IIIPP"           , TYPE_INT        , libmod_gfx_get_real_box_vertex  ), // use my instance, but need graph
    FUNC( "BOX_GET_REAL_VERTEX" , "IPP"             , TYPE_INT        , libmod_gfx_get_real_box_vertex3 ), // use my instance_graph

    /* Fonts */
    FUNC( "FNT_NEW"             , ""                , TYPE_INT        , libmod_gfx_fnt_new              ),
    FUNC( "FNT_NEW"             , "I"               , TYPE_INT        , libmod_gfx_fnt_new_charset      ),
    FUNC( "FNT_NEW"             , "IIIIIIII"        , TYPE_INT        , libmod_gfx_fnt_new_from_bitmap  ),
    FUNC( "FNT_NEW"             , "IIIIIIIIS"       , TYPE_INT        , libmod_gfx_fnt_new_from_bitmap2 ),
    FUNC( "FNT_NEW"             , "IIIIIIIIIIII"    , TYPE_INT        , libmod_gfx_fnt_new_from_bitmap3 ),
    FUNC( "FNT_NEW"             , "IIIIIIIIIIIIS"   , TYPE_INT        , libmod_gfx_fnt_new_from_bitmap4 ),
    FUNC( "FNT_NEW"             , "IIIIIIIIIIIII"   , TYPE_INT        , libmod_gfx_fnt_new_from_bitmap5 ),
    FUNC( "FNT_NEW"             , "IIIIIIIISIIIII"  , TYPE_INT        , libmod_gfx_fnt_new_from_bitmap6 ),
    FUNC( "FNT_NEW"             , "IIIIIIIIIIIIIIIII", TYPE_INT       , libmod_gfx_fnt_new_from_bitmap7 ),
    FUNC( "FNT_NEW"             , "IIIIIIIIIIIISIIIII", TYPE_INT      , libmod_gfx_fnt_new_from_bitmap8 ),
    FUNC( "FNT_LOAD"            , "S"               , TYPE_INT        , libmod_gfx_load_fnt             ),
    FUNC( "FNT_LOAD"            , "SP"              , TYPE_INT        , libmod_gfx_bgload_fnt           ),
    FUNC( "FNT_UNLOAD"          , "I"               , TYPE_INT        , libmod_gfx_unload_fnt           ),
//    FUNC( "FNT_SAVE"            , "IS"              , TYPE_INT        , libmod_gfx_save_fnt             ),
//    FUNC( "BDF_LOAD"            , "S"               , TYPE_INT        , libmod_gfx_load_bdf             ),
//    FUNC( "BDF_LOAD"            , "SP"              , TYPE_INT        , libmod_gfx_bgload_bdf           ),
    FUNC( "GLYPH_GET"           , "II"              , TYPE_INT        , libmod_gfx_get_glyph            ),
    FUNC( "GLYPH_SET"           , "IIII"            , TYPE_INT        , libmod_gfx_set_glyph            ),

    /* Draw */

    FUNC( "DRAWING_COLOR"       , "I"               , TYPE_INT         , libmod_gfx_draw_drawing_color          ),
    FUNC( "DRAWING_COLOR"       , "II"              , TYPE_INT         , libmod_gfx_draw_drawing_color2         ),
    FUNC( "DRAWING_RGBA"        , "BBBB"            , TYPE_INT         , libmod_gfx_draw_drawing_rgba           ),
    FUNC( "DRAWING_RGBA"        , "IBBBB"           , TYPE_INT         , libmod_gfx_draw_drawing_rgba2          ),
    FUNC( "DRAWING_BLENDMODE"   , "I"               , TYPE_INT         , libmod_gfx_draw_drawing_blend_mode     ),
    FUNC( "DRAWING_BLENDMODE"   , "II"              , TYPE_INT         , libmod_gfx_draw_drawing_blend_mode2    ),
    FUNC( "DRAWING_BLENDMODE"   , "IIIIII"          , TYPE_INT         , libmod_gfx_draw_drawing_blend_mode3    ),
    FUNC( "DRAWING_BLENDMODE"   , "IIIIIII"         , TYPE_INT         , libmod_gfx_draw_drawing_blend_mode4    ),

    FUNC( "DRAWING_Z"           , ""                , TYPE_INT         , libmod_gfx_draw_drawing_z_get          ),
    FUNC( "DRAWING_Z"           , "I"               , TYPE_INT         , libmod_gfx_draw_drawing_z              ),
    FUNC( "DRAWING_Z"           , "II"              , TYPE_INT         , libmod_gfx_draw_drawing_z2             ),
    FUNC( "DRAWING_MAP"         , "II"              , TYPE_INT         , libmod_gfx_draw_drawing_map            ),

    FUNC( "DRAW_DELETE"         , "I"               , TYPE_INT         , libmod_gfx_draw_delete_drawing         ),

    FUNC( "DRAW_MOVE"           , "III"             , TYPE_INT         , libmod_gfx_draw_move_drawing           ),
    FUNC( "DRAW_COORDS"         , "IPPP"            , TYPE_INT         , libmod_gfx_draw_getcoords              ),

    FUNC( "DRAW_POINT"          , "II"              , TYPE_INT         , libmod_gfx_draw_point                  ),
    FUNC( "DRAW_POINT"          , "III"             , TYPE_INT         , DRWFN_COLOR(point)                     ), // libmod_gfx_draw_point_color

    FUNC( "DRAW_LINE"           , "IIII"            , TYPE_INT         , libmod_gfx_draw_line                   ),
    FUNC( "DRAW_LINE"           , "IIIII"           , TYPE_INT         , DRWFN_COLOR(line)                      ), // libmod_gfx_draw_line_color

    FUNC( "DRAW_RECTANGLE"      , "IIII"            , TYPE_INT         , libmod_gfx_draw_rectangle              ),
    FUNC( "DRAW_RECTANGLE"      , "IIIII"           , TYPE_INT         , DRWFN_COLOR(rectangle)                 ), // libmod_gfx_draw_rectangle_color

    FUNC( "DRAW_RECTANGLE_FILLED", "IIII"           , TYPE_INT         , libmod_gfx_draw_rectangle_filled       ),
    FUNC( "DRAW_RECTANGLE_FILLED", "IIIII"          , TYPE_INT         , DRWFN_COLOR(rectangle_filled)          ), // libmod_gfx_draw_rectangle_filled_color

#if ENABLE_MULTIDRAW
    FUNC( "DRAW_POINTS"         , "IP"              , TYPE_INT         , libmod_gfx_draw_points                 ),
    FUNC( "DRAW_POINTS"         , "IPI"             , TYPE_INT         , DRWFN_COLOR(points)                    ), // libmod_gfx_draw_points_color

    FUNC( "DRAW_LINES"          , "IP"              , TYPE_INT         , libmod_gfx_draw_lines                  ),
    FUNC( "DRAW_LINES"          , "IPI"             , TYPE_INT         , DRWFN_COLOR(lines)                     ), // libmod_gfx_draw_lines_color

    FUNC( "DRAW_RECTANGLES"     , "IP"              , TYPE_INT         , libmod_gfx_draw_rectangles             ),
    FUNC( "DRAW_RECTANGLES"     , "IPI"             , TYPE_INT         , DRWFN_COLOR(rectangles)                ), // libmod_gfx_draw_rectangles_color

    FUNC( "DRAW_RECTANGLES_FILLED", "IP"            , TYPE_INT         , libmod_gfx_draw_rectangles_filled      ),
    FUNC( "DRAW_RECTANGLES_FILLED", "IPI"           , TYPE_INT         , DRWFN_COLOR(rectangles_filled)         ), // libmod_gfx_draw_rectangles_filled_color
#endif

    FUNC( "DRAW_CIRCLE"         , "III"             , TYPE_INT         , libmod_gfx_draw_circle                 ),
    FUNC( "DRAW_CIRCLE"         , "IIII"            , TYPE_INT         , DRWFN_COLOR(circle)                    ), // libmod_gfx_draw_circle_color
    FUNC( "DRAW_CIRCLE_FILLED"  , "III"             , TYPE_INT         , libmod_gfx_draw_circle_filled          ),
    FUNC( "DRAW_CIRCLE_FILLED"  , "IIII"            , TYPE_INT         , DRWFN_COLOR(circle_filled)             ), // libmod_gfx_draw_circle_filled_color

    FUNC( "DRAW_CURVE"          , "IIIIIIIII"       , TYPE_INT         , libmod_gfx_draw_bezier                 ),
    FUNC( "DRAW_CURVE"          , "IIIIIIIIII"      , TYPE_INT         , DRWFN_COLOR(bezier)                    ), // libmod_gfx_draw_bezier_color

#ifdef USE_SDL2_GPU
    FUNC( "DRAW_ARC"            , "IIIII"           , TYPE_INT         , libmod_gfx_draw_arc                    ),
    FUNC( "DRAW_ARC"            , "IIIIII"          , TYPE_INT         , DRWFN_COLOR(arc)                       ), // libmod_gfx_draw_arc_color
    FUNC( "DRAW_ARC_FILLED"     , "IIIII"           , TYPE_INT         , libmod_gfx_draw_arc_filled             ),
    FUNC( "DRAW_ARC_FILLED"     , "IIIIII"          , TYPE_INT         , DRWFN_COLOR(arc_filled)                ), // libmod_gfx_draw_arc_filled_color

    FUNC( "DRAW_ELLIPSE"        , "IIIII"           , TYPE_INT         , libmod_gfx_draw_ellipse                ),
    FUNC( "DRAW_ELLIPSE"        , "IIIIII"          , TYPE_INT         , DRWFN_COLOR(ellipse)                   ), // libmod_gfx_draw_ellipse_color
    FUNC( "DRAW_ELLIPSE_FILLED" , "IIIII"           , TYPE_INT         , libmod_gfx_draw_ellipse_filled         ),
    FUNC( "DRAW_ELLIPSE_FILLED" , "IIIIII"          , TYPE_INT         , DRWFN_COLOR(ellipse_filled)            ), // libmod_gfx_draw_ellipse_filled_color

    FUNC( "DRAW_SECTOR"         , "IIIIII"          , TYPE_INT         , libmod_gfx_draw_sector                 ),
    FUNC( "DRAW_SECTOR"         , "IIIIIII"         , TYPE_INT         , DRWFN_COLOR(sector)                    ), // libmod_gfx_draw_sector_color
    FUNC( "DRAW_SECTOR_FILLED"  , "IIIIII"          , TYPE_INT         , libmod_gfx_draw_sector_filled          ),
    FUNC( "DRAW_SECTOR_FILLED"  , "IIIIIII"         , TYPE_INT         , DRWFN_COLOR(sector_filled)             ), // libmod_gfx_draw_sector_filled_color

    FUNC( "DRAW_TRIANGLE"       , "IIIIII"          , TYPE_INT         , libmod_gfx_draw_triangle               ),
    FUNC( "DRAW_TRIANGLE"       , "IIIIIII"         , TYPE_INT         , DRWFN_COLOR(triangle)                  ), // libmod_gfx_draw_triangle_color
    FUNC( "DRAW_TRIANGLE_FILLED", "IIIIII"          , TYPE_INT         , libmod_gfx_draw_triangle_filled        ),
    FUNC( "DRAW_TRIANGLE_FILLED", "IIIIIII"         , TYPE_INT         , DRWFN_COLOR(triangle_filled)           ), // libmod_gfx_draw_triangle_filled_color

    FUNC( "DRAW_RECTANGLE_ROUND"       , "IIIII"    , TYPE_INT         , libmod_gfx_draw_rectangle_round        ),
    FUNC( "DRAW_RECTANGLE_ROUND"       , "IIIIII"   , TYPE_INT         , DRWFN_COLOR(rectangle_round)           ), // libmod_gfx_draw_rectangle_round_color
    FUNC( "DRAW_RECTANGLE_ROUND_FILLED", "IIIII"    , TYPE_INT         , libmod_gfx_draw_rectangle_round_filled ),
    FUNC( "DRAW_RECTANGLE_ROUND_FILLED", "IIIIII"   , TYPE_INT         , DRWFN_COLOR(rectangle_round_filled)    ), // libmod_gfx_draw_rectangle_round_filled_color

    FUNC( "DRAW_POLYGON"        , "IP"              , TYPE_INT         , libmod_gfx_draw_polygon                ),
    FUNC( "DRAW_POLYGON"        , "IPI"             , TYPE_INT         , DRWFN_COLOR(polygon)                   ), // libmod_gfx_draw_polygon_color
    FUNC( "DRAW_POLYGON_FILLED" , "IP"              , TYPE_INT         , libmod_gfx_draw_polygon_filled         ),
    FUNC( "DRAW_POLYGON_FILLED" , "IPI"             , TYPE_INT         , DRWFN_COLOR(polygon_filled)            ), // libmod_gfx_draw_polygon_filled_color

    FUNC( "DRAW_POLYLINE"       , "IPI"             , TYPE_INT         , libmod_gfx_draw_polyline               ),
    FUNC( "DRAW_POLYLINE"       , "IPII"            , TYPE_INT         , DRWFN_COLOR(polyline)                  ), // libmod_gfx_draw_ellipse_color

    FUNC( "DRAW_SET_THICKNESS"  , "F"               , TYPE_FLOAT       , libmod_gfx_draw_set_thickness          ),
    FUNC( "DRAW_SET_THICKNESS"  , "IF"              , TYPE_FLOAT       , libmod_gfx_draw_set_thickness2         ),
    FUNC( "DRAW_GET_THICKNESS"  , ""                , TYPE_FLOAT       , libmod_gfx_draw_get_thickness          ),
    FUNC( "DRAW_GET_THICKNESS"  , "I"               , TYPE_FLOAT       , libmod_gfx_draw_get_thickness2         ),

#endif

    /* pathfind */
    FUNC( "PATH_NEW"            , "II"              , TYPE_POINTER    , libmod_gfx_path_new                     ),
    FUNC( "PATH_DESTROY"        , "P"               , TYPE_INT        , libmod_gfx_path_destroy                 ),
    FUNC( "PATH_FIND"           , "PIIIII"          , TYPE_POINTER    , libmod_gfx_path_find                    ),
    FUNC( "PATH_FIND"           , "PIIIIIII"        , TYPE_POINTER    , libmod_gfx_path_find2                   ),
    FUNC( "PATH_FREE_RESULTS"   , "P"               , TYPE_INT        , libmod_gfx_path_free_results            ),

    FUNC( "TEXTURE_SET_QUALITY" , "I"               , TYPE_INT        , libmod_gfx_set_texture_quality          ),

    FUNC( "MAP_SET_PALETTE"     , "IIIIP"           , TYPE_INT        , libmod_gfx_set_palette                  ),
    FUNC( "MAP_GET_PALETTE"     , "IIIIP"           , TYPE_INT        , libmod_gfx_get_palette                  ),

    /* shaders */

    FUNC( "SHADER_GET_LANGUAGE"         , ""               , TYPE_INT        , libmod_gfx_shader_get_language          ),
    FUNC( "SHADER_GET_MIN_VERSION"      , ""               , TYPE_INT        , libmod_gfx_shader_get_min_version       ),
    FUNC( "SHADER_GET_MAX_VERSION"      , ""               , TYPE_INT        , libmod_gfx_shader_get_max_version       ),

    FUNC( "SHADER_CREATE"               , "SS"             , TYPE_POINTER    , libmod_gfx_shader_create                ),
    FUNC( "SHADER_FREE"                 , "P"              , TYPE_INT        , libmod_gfx_shader_free                  ),
    FUNC( "MAP_SHADER"                  , "P"              , TYPE_INT        , libmod_gfx_map_shader                   ),
    FUNC( "MAP_SHADER"                  , "PP"             , TYPE_INT        , libmod_gfx_map_shader_params            ),
    FUNC( "SHADER_GET_MESSAGE"          , ""               , TYPE_STRING     , libmod_gfx_shader_get_message           ),

#if 0
    FUNC( "SHADER_GETATTRIBUTELOCATION" , "PS"             , TYPE_INT        , libmod_gfx_shader_getattributelocation  ),
#endif
    FUNC( "SHADER_GET_PARAM_LOCATION"   , "PS"             , TYPE_INT        , libmod_gfx_shader_getuniformlocation    ),

    FUNC( "SHADER_CREATE_PARAMS"        , "I"              , TYPE_POINTER    , libmod_gfx_shader_create_parameters     ),

    FUNC( "SHADER_FREE_PARAMS"          , "P"              , TYPE_INT        , libmod_gfx_shader_free_parameters       ),

    FUNC( "SHADER_SET_PARAM"            , "PIII"           , TYPE_INT        , libmod_gfx_shader_setparam              ),
    FUNC( "SHADER_SET_PARAM"            , "PIIF"           , TYPE_INT        , libmod_gfx_shader_setparam_float        ),
    FUNC( "SHADER_SET_PARAM"            , "PIIIII"         , TYPE_INT        , libmod_gfx_shader_setparam_image        ),
    FUNC( "SHADER_SET_PARAM"            , "PIIIP"          , TYPE_INT        , libmod_gfx_shader_setparam_vector       ),
    FUNC( "SHADER_SET_PARAM"            , "PIIPIIII"       , TYPE_INT        , libmod_gfx_shader_setparam_matrix       ),

    FUNC( "SHADER_GET_PARAM"            , "PIPP"           , TYPE_INT        , libmod_gfx_shader_getparam              ),
    FUNC( "SHADER_GET_PARAM"            , "PIPPP"          , TYPE_INT        , libmod_gfx_shader_getparam_vector       ),
    FUNC( "SHADER_GET_PARAM"            , "PIPPPPPP"       , TYPE_INT        , libmod_gfx_shader_getparam_matrix       ),

    /* MEDIA */

    FUNC( "MEDIA_LOAD"                  , "SP"          , TYPE_POINTER      , libmod_gfx_media_load                 ),
    FUNC( "MEDIA_LOAD"                  , "SPI"         , TYPE_POINTER      , libmod_gfx_media_load2                ),
    FUNC( "MEDIA_UNLOAD"                , "P"           , TYPE_INT          , libmod_gfx_media_unload               ),
    FUNC( "MEDIA_PLAY"                  , "P"           , TYPE_INT          , libmod_gfx_media_play                 ),
    FUNC( "MEDIA_PAUSE"                 , "P"           , TYPE_INT          , libmod_gfx_media_pause                ),
    FUNC( "MEDIA_PAUSE"                 , "PI"          , TYPE_INT          , libmod_gfx_media_pause_action         ),
    FUNC( "MEDIA_RESUME"                , "P"           , TYPE_INT          , libmod_gfx_media_resume               ),
    FUNC( "MEDIA_STOP"                  , "P"           , TYPE_INT          , libmod_gfx_media_stop                 ),
    FUNC( "MEDIA_GET_TIME"              , "P"           , TYPE_INT          , libmod_gfx_media_get_time             ),
    FUNC( "MEDIA_GET_DURATION"          , "P"           , TYPE_INT          , libmod_gfx_media_get_duration         ),
    FUNC( "MEDIA_GET_STATUS"            , "P"           , TYPE_INT          , libmod_gfx_media_get_status           ),
    FUNC( "MEDIA_GET_MUTE"              , "P"           , TYPE_INT          , libmod_gfx_media_get_mute             ),
    FUNC( "MEDIA_SET_MUTE"              , "PI"          , TYPE_INT          , libmod_gfx_media_set_mute             ),
    FUNC( "MEDIA_GET_VOLUME"            , "P"           , TYPE_INT          , libmod_gfx_media_get_volume           ),
    FUNC( "MEDIA_SET_VOLUME"            , "PI"          , TYPE_INT          , libmod_gfx_media_set_volume           ),

    FUNC( NULL                          , NULL          , 0                 , NULL                                  )
};

/* --------------------------------------------------------------------------- */

char * __bgdexport( libmod_gfx, modules_dependency )[] = {
    "libmod_input",
    NULL
};

/* --------------------------------------------------------------------------- */

#endif
