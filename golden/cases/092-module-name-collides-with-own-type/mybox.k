module mybox type T;

pub modifier box { T val; }

pub inline box make(T v) { return (box){v}; }
pub inline child T begin(parent box b) { return b.val; }
