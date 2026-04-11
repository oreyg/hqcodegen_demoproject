/**
 * Test script that exercises generated HashLink bindings for sample::FWidget.
 * Calls SetId, SetScale, GetId, GetScale, and Dot - each writes to a C++ global.
 */

@:hlNative("sample")
class FWidget {
    public var _bytes:hl.Bytes;

    @:hlNative("sample", "FWidget_construct")
    public static function _construct():hl.Bytes { return null; }

    public function new() {
        _bytes = _construct();
    }

    @:hlNative("sample", "FWidget_set_id")
    public static function setId(self:hl.Bytes, id:Int):Void {}

    @:hlNative("sample", "FWidget_get_id")
    public static function getId(self:hl.Bytes):Int { return 0; }

    @:hlNative("sample", "FWidget_set_scale")
    public static function setScale(self:hl.Bytes, s:Float):Void {}

    @:hlNative("sample", "FWidget_get_scale")
    public static function getScale(self:hl.Bytes):Float { return 0.0; }

    @:hlNative("sample", "FWidget_set_result")
    public static function setResult(self:hl.Bytes, s:Bool):Void {}
}

@:hlNative("sample")
class SampleNative {
    @:hlNative("sample", "dot")
    public static function dot(a:Float, b:Float):Float { return 0.0; }
}

class Script {
    static function main() {
        trace("TestHaxeBindings: start");

        var w = new FWidget();
        FWidget.setId(w._bytes, 42);
        FWidget.setScale(w._bytes, 2.5);
        var id    = FWidget.getId(w._bytes);
        var scale = FWidget.getScale(w._bytes);
        var dot   = SampleNative.dot(3.0, 4.0);
        FWidget.setResult(w._bytes, id == 42 && dot == 12.0 && scale == 2.5);
    }
}
