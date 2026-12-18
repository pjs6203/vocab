#import "PhoneLayout.h"
// Display the B defaults without changing opt, its sync timestamp, or any
// tablet or quiz sizes just because an iPhone opened the reader.
static ReadingType readerType(void){
    return readingType(surface.pad,On(db[@"phoneExactType"]),
        Int(opt[@"wordPx"]),Int(opt[@"meaningPx"]),Int(opt[@"examplePx"]));
}
static long readerPoints(Str key){
    ReadingType t=readerType();
    return (long)(EQ(key,@"wordPx")?t.word:EQ(key,@"meaningPx")?t.meaning:t.translation);
}
static void editReaderPoints(Str key,long n){
    if(!surface.pad){
        ReadingType t=readerType();
        opt[@"wordPx"]=@((long)t.word);opt[@"meaningPx"]=@((long)t.meaning);
        opt[@"examplePx"]=@((long)t.translation);
    }
    opt[key]=@(n);
    // An intentional return to 28/16/14 must stay selectable.
    if(!surface.pad)db[@"phoneExactType"]=@(legacyType(Int(opt[@"wordPx"]),Int(opt[@"meaningPx"]),Int(opt[@"examplePx"])));
    touch(@"opt");
}
