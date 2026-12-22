/* Win32 bevels keep their light source in both themes. The A8 sidecar records
 * semantic system-color roles without changing guest GDI pixels or ROP inputs. */
static cairo_user_data_key_t edge_roles_key;
static void edge_roles_destroy(void *data) { cairo_surface_destroy(data); }
static cairo_surface_t *edge_roles(cairo_surface_t *image,int create) {
    cairo_surface_t *roles=cairo_surface_get_user_data(image,&edge_roles_key);
    if(!roles && create) {
        roles=cairo_image_surface_create(CAIRO_FORMAT_A8,cairo_image_surface_get_width(image),cairo_image_surface_get_height(image));
        if(cairo_surface_status(roles)!=CAIRO_STATUS_SUCCESS || cairo_surface_set_user_data(image,&edge_roles_key,roles,edge_roles_destroy)!=CAIRO_STATUS_SUCCESS) { cairo_surface_destroy(roles);return NULL; }
    }
    return roles;
}
static cairo_t *edge_role_context(DC *d,int create) {
    cairo_surface_t *roles=edge_roles(d->surface,create);if(!roles) return NULL;
    cairo_t *cr=cairo_create(roles);cairo_matrix_t matrix;cairo_get_matrix(d->cr,&matrix);cairo_set_matrix(cr,&matrix);
    cairo_rectangle_list_t *clips=cairo_copy_clip_rectangle_list(d->cr);
    if(clips->status==CAIRO_STATUS_SUCCESS) { for(int i=0;i<clips->num_rectangles;i++) { cairo_rectangle_t r=clips->rectangles[i];cairo_rectangle(cr,r.x,r.y,r.width,r.height); }cairo_clip(cr); }
    else { double x,y,r,b;cairo_clip_extents(d->cr,&x,&y,&r,&b);cairo_rectangle(cr,x,y,r-x,b-y);cairo_clip(cr); }
    cairo_rectangle_list_destroy(clips);cairo_set_operator(cr,CAIRO_OPERATOR_SOURCE);cairo_set_antialias(cr,CAIRO_ANTIALIAS_NONE);return cr;
}
static void edge_clear(DC *d,int x,int y,int width,int height,int frame) {
    cairo_t *cr=edge_role_context(d,0);if(!cr) return;
    cairo_set_source_rgba(cr,0,0,0,0);
    if(frame) { cairo_rectangle(cr,x,y,width,1);cairo_rectangle(cr,x,y+height-1,width,1);cairo_rectangle(cr,x,y,1,height);cairo_rectangle(cr,x+width-1,y,1,height); }
    else cairo_rectangle(cr,x,y,width,height);
    cairo_fill(cr);cairo_destroy(cr);
}
static uint32_t edge_argb(unsigned role) { uint32_t c=syscolor(role);return 0xff000000u|((c&255)<<16)|(c&0xff00)|((c>>16)&255); }
static uint32_t edge_dark_pixel(unsigned role,uint32_t original) {
    if(original!=edge_argb(role)) return 0;
    switch(role) {
    case 20:return 0xff646973; /* highlight */
    case 22:return 0xff41454e; /* outer raised light */
    case 16:return 0xff191b20; /* shadow */
    case 21:case 6:return 0xff090b0f; /* deep shadow */
    default:return 0;
    }
}
static void edge_band(DC *d,cairo_t *roles,int x,int y,int width,int height,int role) {
    if(role<0 || width<=0 || height<=0) return;
    color(d->cr,syscolor(role));cairo_rectangle(d->cr,x,y,width,height);cairo_fill(d->cr);
    if(roles) { cairo_set_source_rgba(roles,0,0,0,(role+1)/255.);cairo_rectangle(roles,x,y,width,height);cairo_fill(roles); }
}
static void edge_layer(DC *d,cairo_t *roles,int *x,int *y,int *r,int *b,unsigned flags,int light,int shadow) {
    if(flags&2) edge_band(d,roles,*x,*y,*r-*x,1,light);
    if(flags&1) edge_band(d,roles,*x,*y,1,*b-*y,light);
    if(flags&8) edge_band(d,roles,*x,*b-1,*r-*x,1,shadow);
    if(flags&4) edge_band(d,roles,*r-1,*y,1,*b-*y,shadow);
    if(light>=0 || shadow>=0) { if(flags&1) ++*x;if(flags&2) ++*y;if(flags&4) --*r;if(flags&8) --*b; }
}
static int draw_edge(DC *d,int *left,int *top,int *right,int *bottom,unsigned edge,unsigned flags) {
    /* Palette indices are GDI system colors, checked against Wine DrawEdge.
     * Each row is outer top/left, outer bottom/right, inner top/left, inner bottom/right. */
    static const signed char normal[16][4]={
        {-1,-1,-1,-1},{22,21,-1,-1},{16,20,-1,-1},{-1,-1,-1,-1},
        {20,16,-1,-1},{22,21,20,16},{16,20,20,16},{-1,-1,-1,-1},
        {21,22,-1,-1},{22,21,21,22},{16,20,21,22},{-1,-1,-1,-1},
        {-1,-1,-1,-1},{22,21,-1,-1},{16,20,-1,-1},{-1,-1,-1,-1}};
    unsigned type=edge&15;int outer=type&3,inner=type&12,valid=(outer!=3 && inner!=12) || (flags&(0x4000|0x8000));
    int lt=normal[type][0],rb=normal[type][1],li=normal[type][2],ri=normal[type][3];
    if(flags&0x8000) { lt=rb=outer ? 6 : inner ? 5 : -1;li=ri=outer && inner ? 5 : -1; }
    else if(flags&0x4000) { lt=rb=outer ? 16 : inner ? 15 : -1;li=ri=outer && inner ? 15 : -1; }
    else if(flags&0x1000) {
        if(lt==22) lt=20;else if(lt==16) lt=21;else if(lt==20) lt=22;else if(lt==21) lt=16;
        if(li==20) li=22;else if(li==21) li=16;
    }
    int x=*left,y=*top,r=*right,b=*bottom;
    cairo_save(d->cr);cairo_set_antialias(d->cr,CAIRO_ANTIALIAS_NONE);cairo_t *roles=edge_role_context(d,1);
    edge_layer(d,roles,&x,&y,&r,&b,flags,lt,rb);edge_layer(d,roles,&x,&y,&r,&b,flags,li,ri);
    if((flags&0x800) && valid) edge_band(d,roles,x,y,r-x,b-y,(flags&0x8000) ? 5 : 15);
    if(roles) cairo_destroy(roles);cairo_restore(d->cr);
    if(flags&0x2000) { int width=!!outer+!!inner;if(flags&1) *left+=width;if(flags&2) *top+=width;if(flags&4) *right-=width;if(flags&8) *bottom-=width; }
    return !!valid;
}
static void edge_blit(DC *d,DC *src,int x,int y,int width,int height,int sx,int sy,unsigned rop) {
    cairo_surface_t *source=edge_roles(src->surface,0);cairo_t *cr=edge_role_context(d,source && rop==0xcc);if(!cr) return;
    cairo_rectangle(cr,x,y,width,height);cairo_clip(cr);
    if(source && rop==0xcc) {
        cairo_matrix_t matrix;cairo_get_matrix(src->cr,&matrix);double px=sx,py=sy;cairo_matrix_transform_point(&matrix,&px,&py);
        cairo_surface_t *copy=cairo_image_surface_create(CAIRO_FORMAT_A8,width,height);cairo_t *cc=cairo_create(copy);cairo_set_source_surface(cc,source,-px,-py);cairo_paint(cc);cairo_destroy(cc);
        cairo_set_source_surface(cr,copy,x,y);cairo_paint(cr);cairo_surface_destroy(copy);
    }else { cairo_set_source_rgba(cr,0,0,0,0);cairo_paint(cr); }
    cairo_destroy(cr);
}
