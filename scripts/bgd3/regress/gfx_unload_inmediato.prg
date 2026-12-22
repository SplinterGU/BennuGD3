// map_unload justo despues de usar un grafico como origen: el dibujado ya hecho no debe perderse.
// Cada bloque se copia a un mapa nuevo (que pasa a ser destino de un dibujado), se dibuja sobre el fondo y se descarga
// enseguida, sin esperar al fotograma. Con OpenGL el buffer de dibujado de SDL_gpu aun no se habia vaciado y el bloque
// salia en negro.
import "libmod_gfx";
import "libmod_input";
import "libmod_misc";

global
    int bg, src;
end

function int bloque( int px, int py )
private
    int t;
begin
    t = map_new( 20, 20 );
    map_block_copy( 0, t, 0, 0, 0, src, 0, 0, 20, 20, 0 );
    map_put( 0, bg, 0, t, px + 10, py + 10 );
    map_unload( 0, t );
    return 0;
end

function int ronda( int r, int color )
private
    int i, j, ok;
begin
    map_clear( 0, src, color );
    for ( i = 0; i < 6; i++ )
        for ( j = 0; j < 6; j++ )
            bloque( 20 + i * 24, 20 + j * 24 );
        end
    end
    frame;
    for ( i = 0; i < 6; i++ )
        for ( j = 0; j < 6; j++ )
            if ( map_get_pixel( 0, bg, 25 + i * 24, 25 + j * 24 ) == color ) ok++; end
        end
    end
    say( "ronda " + r + ": " + ok + "/36" );
    return ok;
end

process main()
private
    int r;
begin
    set_mode( 320, 240 );
    set_fps( 30, 0 );
    background.file = 0;
    bg = map_new( 320, 240 );
    background.graph = bg;
    src = map_new( 40, 40 );
    ronda( 1, rgb( 255, 0, 0 ) );
    ronda( 2, rgb( 0, 255, 0 ) );
    ronda( 3, rgb( 0, 0, 255 ) );
    ronda( 4, rgb( 255, 255, 0 ) );
end
