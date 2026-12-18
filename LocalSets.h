// A set refers to a dictionary term but owns its spelling and definition.
// Shared favorites use the dictionary key. Local-only keys stay on this device.
static Dict localNames,localRows,localDefs,localSpelling;
#import "CardLibrary.h"
static BOOL imported(Str key){return key.length&&localNames[key]!=nil;}
static BOOL builtIn(Str w){return C[@"words"][w]!=nil;}
static Str face(Str key,Str w){return localSpelling[key][w]?:spelling(w);}
static Str quizSet(Map settings){return settings[@"localSet"]?:@"";}
static BOOL localQuiz(Map q){return On(q[@"deck"][@"local"]);}
static BOOL canUpload(Str key){
    return !(EQ(key,@"quiz")&&(!quiz||localQuiz(quiz)))&&Int(stamps[key])>Int(sent[key])&&db[key]!=nil;
}
static void indexSets(void){
    localNames=DictNew();localRows=DictNew();localDefs=DictNew();localSpelling=DictNew();
    Dict dictionary=[C[@"words"] mutableCopy],index=[C[@"info"] mutableCopy];
    Arr empty=ListNew();
    for(Map set in db[@"imports"]){
        Str key=set[@"id"];List rows=ListNew();Dict defs=DictNew(),spelling=DictNew();
        localNames[key]=set[@"name"];localRows[key]=rows;localDefs[key]=defs;localSpelling[key]=spelling;
        for(Arr card in set[@"cards"]){
            Str w=card[0],raw=card[1],def=card[2];defs[w]=def;spelling[w]=raw;
            [rows addObject:@[w,@"",def,raw]];
            if(!dictionary[w]){
                dictionary[w]=@[w,@"",def,@"",@"",empty,empty,empty];
                index[w]=@[clean(w),clean(def),@"",@[clean(def)],empty];
            }
        }
    }
    indexQLibrary(dictionary,index);
    W=dictionary;I=index;
}
