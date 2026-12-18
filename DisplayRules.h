#ifndef VOCAB_DISPLAY_RULES_H
#define VOCAB_DISPLAY_RULES_H

// Pre-1.4.2 preferences have a single related switch. A missing value
// inherits that switch, but an explicit off always takes precedence.
static inline int relationSetting(int value,int legacy){
    return value<0 ? legacy!=0 : value!=0;
}

// Topic links are a fallback for entries with no lexical links. Switching
// off synonyms must not cause another group to take their place.
static inline int showRelation(long field,int enabled,long synonyms,long confusables,long topics){
    if(!enabled)return 0;
    if(field==5)return synonyms>0;
    if(field==6)return confusables>0;
    return field==7&&topics>0&&!synonyms&&!confusables;
}
#endif
