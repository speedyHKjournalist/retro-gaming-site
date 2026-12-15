// Compute a shared edge in the same direction on both triangles. Contracting
// either multiply into the subtraction can otherwise give two negative
// determinants on a fractional diagonal. Keep the original top-left tie rule.
fn edge(a:vec2f,b:vec2f)->f32 {
    let forward=a.y<b.y || (a.y==b.y && a.x<b.x);
    let p=select(b,a,forward);
    let q=select(a,b,forward);
    let det=p.x*q.y-p.y*q.x;
    return select(-det,det,forward);
}
