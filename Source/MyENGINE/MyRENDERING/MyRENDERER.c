#include "MyRENDERER.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "MyOBJECT_internal.h"
#include "MySHAPE.h"
#include "MyGRAPHICS.h"

//py: __import__("math").gcd(320,240) == 80 => 40 is good

#define BACKGROUND_COLOR MYGRAPHICS_COLOR_BLACK

#define SCREEN_WIDTH  MYLCD_SCREEN_WIDTH
#define SCREEN_HEIGHT MYLCD_SCREEN_HEIGHT

#define CELL_SIZE 40
#define CELL_COLS (SCREEN_WIDTH /CELL_SIZE)
#define CELL_ROWS (SCREEN_HEIGHT/CELL_SIZE)
#define CELL_NUMS (CELL_ROWS	*CELL_COLS)

/*
static void demo_full_screen_redraw() {
	struct ctx_object *object_pool = MyOBJECT_get_object_pool();
	
	MyGRAPHICS_clear_screen(MYGRAPHICS_COLOR_CYAN);	
	for (size_t i = 0; i < MYOBJECT_MAX_OBJECTS; i++) {
		struct ctx_object *obj = &object_pool[i];
		if (obj->active && obj->has_drawable) {
			switch (obj->drawable.component_type) {
				
				case MYDRAWABLE_COMPONENT_RAW_IMAGE:
					MyGRAPHICS_draw_sprite(
						obj->transform.pos.x, 
						obj->transform.pos.y,
						obj->drawable.component.raw_image_ptr.native_size.x,
						obj->drawable.component.raw_image_ptr.native_size.y,
						obj->drawable.component.raw_image_ptr.bitstream_ptr);
					break;
			
				case MYDRAWABLE_COMPONENT_COLOR:
					MyGRAPHICS_draw_rect(
						obj->transform.pos.x, 
						obj->transform.pos.y,
						obj->transform.size.x,
						obj->transform.size.y,
						obj->drawable.component.color);
					break;
		
				default: break;
			
			}			
			
		}
	}

}*/

static uint16_t cell_buffer[CELL_SIZE * CELL_SIZE] = { 0 }; // 3.2Kb
static MyGRAPHICS_target_t cell_surface;

// static const uint16_t object_pool_len = MYOBJECT_MAX_OBJECTS;
static struct ctx_object *object_pool = NULL;
void MyRENDERER_init() {
	object_pool = MyOBJECT_get_object_pool_ptr();
	cell_surface = MyGRAPHICS_target_create_surface(cell_buffer, CELL_SIZE, CELL_SIZE, CELL_SIZE);
	
	// paint all screen with background color
	MyGRAPHICS_target_t lcd_screen = MyGRAPHICS_target_acquire_lcd();
	MyGRAPHICS_clear(lcd_screen, BACKGROUND_COLOR);
	MyGRAPHICS_target_release(&lcd_screen);
	
	// paint first cell buffer with background color
	MyGRAPHICS_clear(cell_surface, BACKGROUND_COLOR);
}

/*
 * Inserisce `new_item` in `buffer_ptr` mantenendo l'array ordinato per `z_index`
 * crescente letto da `object_pool`.
 *
 * - `buffer_ptr`: array di ID della cella corrente.
 * - `buffer_len`: capacita' massima di `buffer_ptr`.
 * - `item_count`:      puntatore al numero di ID validi attualmente in `buffer_ptr`
 */
static inline bool insert_id_sorted_by_z_index(
    uint16_t 				*buffer_ptr,
    uint16_t 				 buffer_len,
    uint16_t 				*item_count,
    const struct ctx_object *pool_ptr,
    uint16_t 				 pool_len,
    uint16_t 				 new_item,
	bool					 ascending
) {
    if (!buffer_ptr || !item_count || !pool_ptr || buffer_len == 0) return false;
    if ((size_t)new_item >= pool_len) return false;

    size_t n = *item_count;
    if (n > buffer_len) n = buffer_len;

    if (n == buffer_len) {
        printf("ERRORE: buffer cella pieno (cap=%u), impossibile inserire id=%u\n",	(unsigned)buffer_len, (unsigned)new_item);
        return false;
    }

    const uint8_t new_layer = pool_ptr[new_item].drawable.z_index;

    /* Parte da `n`, cerca la posizione per `new_item` e shifta a destra gli ID con z_index maggiore */
    size_t i = n;
    if (ascending) {
        /* Crescente: shifta a destra gli ID con z_index strettamente maggiore */
        while (i > 0 && pool_ptr[buffer_ptr[i - 1]].drawable.z_index > new_layer) {
            buffer_ptr[i] = buffer_ptr[i - 1];
            i--;
        }
    } else {
        /* Decrescente: shifta a destra gli ID con z_index strettamente minore */
        while (i > 0 && pool_ptr[buffer_ptr[i - 1]].drawable.z_index < new_layer) {
            buffer_ptr[i] = buffer_ptr[i - 1];
            i--;
        }
    }

    buffer_ptr[i] = new_item;
    *item_count = n + 1;
    return true;
}

static void draw_cell(MySHAPE_rect_t cell) {
	if (object_pool == NULL) return;
	
	// buffer of objects to render for this cell
	uint16_t cell_ids[MYOBJECT_MAX_OBJECTS];
	uint16_t ids_counter = 0;
	
	// check all sprites and see if their object size and pos overlap with the current cell
	for (size_t i = 0; i < MYOBJECT_MAX_OBJECTS; i++) {
		struct ctx_object *obj = &object_pool[i];
		if (!obj->active || !obj->has_drawable) continue;
		
		// check if current object is inside the cell
		bool colliding = MySHAPE_is_colliding_rect_rect(cell, (MySHAPE_rect_t){
			object_pool[i].transform.pos, 
			object_pool[i].transform.size
		});
		
		// check if current object was inside the cell last frame
		bool was_colliding = MySHAPE_is_colliding_rect_rect(cell, (MySHAPE_rect_t){
			object_pool[i].prev_transform.pos, 
			object_pool[i].prev_transform.size
		});
		
		// if object in cell save it to a buffer to render it later
		if (colliding || was_colliding) {
            insert_id_sorted_by_z_index(
                cell_ids,
                MYOBJECT_MAX_OBJECTS,
                &ids_counter,
                object_pool,
                MYOBJECT_MAX_OBJECTS,
                (uint16_t) i,
				true);
		}
	}
	
	// #define GRID_DEBUG
	#ifndef GRID_DEBUG
	// if no object, then avoid cell redraw
	if (ids_counter == 0) return;
	#else
	if (ids_counter == 0) {
		// return;
		MyGRAPHICS_clear(cell_surface, MYGRAPHICS_COLOR_YELLOW);
	} else
	#endif
	
	// foreach item in the buffer get the intersection and paint it in the cell
	for (size_t i = 0; i < ids_counter; i++) {
		struct ctx_object *obj = &object_pool[cell_ids[i]];
		
		switch (obj->drawable.component_type) {
				
			case MYDRAWABLE_COMPONENT_RAW_IMAGE:
				MyGRAPHICS_draw_sprite(cell_surface,
					obj->transform.pos.x, 
					obj->transform.pos.y,
					obj->drawable.component.raw_image_ptr.native_size.x,
					obj->drawable.component.raw_image_ptr.native_size.y,
					obj->drawable.component.raw_image_ptr.bitstream_ptr,
					obj->drawable.component.raw_image_ptr.native_size.x);
				break;
		
			case MYDRAWABLE_COMPONENT_COLOR:
				MyGRAPHICS_draw_rect(cell_surface,
					obj->transform.pos.x - cell.pos.x, 
					obj->transform.pos.y - cell.pos.y,
					obj->transform.size.x,
					obj->transform.size.y,
					obj->drawable.component.color);
				break;
	
			default: printf("Drawable Component not yet implemented!"); break;
		
		}		
		
	}
	
	MyGRAPHICS_target_t lcd_screen = MyGRAPHICS_target_acquire_lcd();
	MyGRAPHICS_draw_surface(lcd_screen, cell_surface, cell.pos.x, cell.pos.y);
	MyGRAPHICS_target_release(&lcd_screen);
	MyGRAPHICS_clear(cell_surface, BACKGROUND_COLOR);
	
}

void MyRENDERER_render(void) {
	if (object_pool == NULL) return;
	
	// iterate on each cell
	for (size_t i = 0; i < CELL_NUMS; i++) {
		MySHAPE_rect_t cell = (MySHAPE_rect_t){
			(vec2_int16_t){
				(i % CELL_COLS) * CELL_SIZE, 
				(i / CELL_COLS) * CELL_SIZE
			},
			(vec2_uint16_t){CELL_SIZE, CELL_SIZE}
		};
		
		draw_cell(cell);
		
	}
    
}